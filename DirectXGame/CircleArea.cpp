#include "CircleArea.h"
#include "CircleGeometry.h"
#include "MyMathUtility.h"
#include "TopDownMap.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

void CircleArea::Initialize(const CircleAssets& assets, const TopDownMap* map)
{
	assets_ = assets;
	map_ = map;
	for (auto& transform : transforms_) { transform.Initialize(); }
	for (auto& color : colors_) { color.Initialize(); }
}

void CircleArea::SetShape(const Vector3& center, float radius, float yaw, float halfAngle)
{
	if (!IsAvailable() || !map_) { return; }
	if (radius_ == radius && yaw_ == yaw && halfAngle_ == halfAngle && center_.x == center.x && center_.z == center.z && center_.y == center.y) { return; }
	center_ = center; radius_ = radius; yaw_ = yaw; halfAngle_ = halfAngle;
	const auto geometry = BuildCircleGeometry(*map_, center.x, center.z, radius, yaw, halfAngle);
	const bool sameMesh = !geometry.useOriginalModel && !original_ && geometry.perimeter.size() == cachedPerimeter_.size() &&
		std::equal(geometry.perimeter.begin(), geometry.perimeter.end(), cachedPerimeter_.begin(),
			[](const auto& a, const auto& b) { return a.x == b.x && a.forward == b.forward; });
	original_ = geometry.useOriginalModel;
	if (sameMesh && clippedMeshes_[0]) { return; }
	cachedPerimeter_ = geometry.perimeter;
	for (auto& mesh : clippedMeshes_) { mesh.reset(); }
	if (original_ || geometry.perimeter.size() < 2) { return; }
	std::vector<Mesh::VertexPosNormalUv> vertices;
	std::vector<uint32_t> indices;
	vertices.push_back({{0, 0, 0}, {0, 0, -1}, {CircleAssets::kCenterU, CircleAssets::kCenterV}});
	for (const auto& point : geometry.perimeter)
	{
		vertices.push_back({{point.x, point.forward, 0}, {0, 0, -1},
			{CircleAssets::kCenterU - point.forward * CircleAssets::kTextureRadius * 0.5f,
			CircleAssets::kCenterV + point.x * CircleAssets::kTextureRadius * 0.5f}});
	}
	for (uint32_t index = 1; index + 1 < vertices.size(); ++index)
	{
		indices.insert(indices.end(), {0, index, index + 1, 0, index + 1, index});
	}
	for (std::size_t layer = 0; layer < clippedMeshes_.size(); ++layer)
	{
		auto mesh = std::make_unique<Mesh>();
		for (const auto& vertex : vertices) { mesh->AddVertex(vertex); }
		for (uint32_t index : indices) { mesh->AddIndex(index); }
		Model* source = layer == 0 ? assets_.model : assets_.ringModel;
		mesh->SetMaterial(source->GetMeshes().front()->GetMaterial());
		mesh->CreateBuffers();
		clippedMeshes_[layer] = std::move(mesh);
	}
}

void CircleArea::PrepareTransform(std::size_t index, float factor)
{
	const float size = radius_ * factor / (original_ ? CircleAssets::kTextureRadius : 1.0f);
	const float offset = original_ ? (1.0f - 2.0f * CircleAssets::kCenterU) * size : 0.0f;
	// circle.objとring.objはUVの向きが異なるので、画像中心の1pxのずれを各モデルで補正する。
	const float localX = index == 1 ? offset : 0.0f;
	const float localForward = index == 1 ? 0.0f : offset;
	auto& transform = transforms_[index];
	transform.translation_ = {center_.x - std::cos(yaw_) * localX - std::sin(yaw_) * localForward,
		center_.y + static_cast<float>(index) * 0.006f, center_.z + std::sin(yaw_) * localX - std::cos(yaw_) * localForward};
	transform.rotation_ = {std::numbers::pi_v<float> * 0.5f, yaw_, 0};
	transform.scale_ = {size, size, 0.01f};
	transform.matWorld_ = MyMathUtility::MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
	transform.TransferMatrix();
}

void CircleArea::Draw(Camera& camera, const Vector4& fill, const Vector4& edge, float progress)
{
	if (!IsAvailable() || (!original_ && !clippedMeshes_[0]) || radius_ <= 0.0f) { return; }
	if (fill.w > 0.0f)
	{
		PrepareTransform(0, 1); colors_[0].SetColor(fill);
		DrawLayer(0, camera);
	}
	if (edge.w > 0.0f)
	{
		PrepareTransform(1, 1); colors_[1].SetColor(edge);
		DrawLayer(1, camera);
	}
	if (progress > 0.001f)
	{
		PrepareTransform(2, std::clamp(progress, 0.0f, 1.0f));
		colors_[2].SetColor({edge.x, edge.y, edge.z, 0.32f * edge.w});
		DrawLayer(2, camera);
	}
}

void CircleArea::DrawLayer(std::size_t index, Camera& camera)
{
	if (original_)
	{
		(index == 1 ? assets_.ringModel : assets_.model)->Draw(transforms_[index], camera, &colors_[index]);
		return;
	}
	// KamataEngineの公開Mesh/ModelCommon APIを使い、円画像を同じマテリアルのまま切り取る。
	auto* common = ModelCommon::GetInstance();
	auto* commands = common->GetCommandList();
	common->LightCommand();
	common->TransformCommand(transforms_[index], camera);
	colors_[index].SetGraphicsCommand(commands, static_cast<UINT>(Model::RootParameter::kObjectColor));
	clippedMeshes_[index == 1 ? 1 : 0]->Draw(commands, static_cast<UINT>(Model::RootParameter::kMaterial));
}
