# Meshes

## Imported Meshes

Meshes can either be imported via mist::Importer that uses the assimp importer under the hood and allows models in various formats to be used.

Currently importer only supports importing meshes and any additional data wont be used.

Example of an import in code with transform and materials set:
```C/C++
testMeshes = mist::Importer::ImportMeshes("assets/models/LightCycle.obj", true);
{
	const entt::entity triEntity = sm->CreateEntity();
	mist::Transform& testT = sm->AddComponent<mist::Transform>(triEntity, glm::vec3(-2, 0, 0), glm::quat_identity<float, glm::defaultp>(), glm::vec3(1.0f));
	sm->AddComponent<mist::MeshRenderer>(triEntity, testT, testMeshes[0]);
	sm->AddComponent<mist::MaterialRef>(triEntity, material);
}
```

## Procedural Meshes

Additionally meshes can also just be defined in code and then rendered similarly to imported meshes.

For example for a quad its creation would look like this:
```C/C++
std::vector<mist::Vertex> verts = {
	{{ -1.0f, -1.0f, 0.0f }, {0,0,0}},
	{{ -1.0f,  1.0f, 0.0f }, {0,0,0}},
	{{  1.0f, -1.0f, 0.0f }, {0,0,0}},
	{{  1.0f,  1.0f, 0.0f }, {0,0,0}}
};

std::vector<uint32_t> indices = {
	0, 1, 2,
	3, 2, 1
};

std::shared_ptr<mist::Mesh> testMesh = std::make_shared<mist::Mesh>(verts, indices);
testMesh->GenerateNormals();
{
	const entt::entity triEntity = sm->CreateEntity();
	mist::Transform& testT = sm->AddComponent<mist::Transform>(triEntity, glm::vec3(2, 0, 0));
	sm->AddComponent<mist::MeshRenderer>(triEntity, testT, testMesh);
	sm->AddComponent<mist::MaterialRef>(triEntity, material);
}
```