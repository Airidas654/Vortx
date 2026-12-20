#pragma once

#include "EngineAPI.h"

#include "SimpleAPI/GameObject.h"
#include "SimpleAPI/Transform.h"

#include "ECS/Registry.h"

#include <optional>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <algorithm>

namespace Vortx
{

	class ENGINE_API Scene
	{
	public:

		std::string path;

		std::unordered_map<AssetID, GameObject> gameObjectsRegister;

		void ChangeTransformParent(Transform& transform, std::optional<Transform>& parent);
		void ChangeTransformParent(Transform& transform, std::optional<Transform>& parent, uint32_t index);

		GameObject CreateGameObject();

		void DestroyGameObject(GameObject gameObject);

		void UpdateTransforms();

		static std::unique_ptr<Scene>& Current();

		Registry& GetRegistry() { return registry; };

		std::vector<Transform>& GetChildren() { return children; }

		std::vector<uint8_t> Serialize();

		void Deserialize(const std::vector<uint8_t>& data);

		void SyncAssets();

		void MarkAssetsDirty() { assetsDirty = true; }
		void SyncAssetsIfDirty();

	private:
		Registry registry;
		std::vector<Transform> children;
		
		bool assetsDirty = true;

		void DetachFromParent(Transform& transform);
	};
}