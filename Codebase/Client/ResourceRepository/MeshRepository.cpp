#include "pch.h"
#include "MeshRepository.h"

MeshRepository MeshRepository::m_this;

bool MeshResource::_read(std::string path)
{
	return FbxLoader::load(*mesh.get(), path);
}

MeshRepository* MeshRepository::getInstance()
{
	return &m_this;
}

void MeshRepository::preloadMeshes()
{
	m_preloadThread = std::make_shared<std::thread>(&MeshRepository::meshPreloader, this);
}

void MeshRepository::waitForPreload()
{
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

MeshRepository::MeshRepository() : ResourceRepository<MeshResource>("Mesh", MESH_PATH)
{

}

MeshRepository::~MeshRepository()
{
	if (m_preloadThread != nullptr)
		m_preloadThread->detach();
}

void MeshRepository::meshPreloader()
{
	//Equipment
	MeshRepository::getInstance()->get("Pickaxe.fbx");
	MeshRepository::getInstance()->get("pickaxe_gold.fbx");
	MeshRepository::getInstance()->get("grapplingHook.fbx");
	MeshRepository::getInstance()->get("rope.fbx");
	MeshRepository::getInstance()->get("grapplinghook_gold.fbx");
	MeshRepository::getInstance()->get("Bomb.fbx");
	MeshRepository::getInstance()->get("Bomb_fuse.fbx");
	MeshRepository::getInstance()->get("bomb_cluster.fbx");

	//Minerals
	std::vector<std::vector<std::string>> mineralSets = {
		{"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		{"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		{"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		{"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
	};
	for (size_t iSet = 0; iSet < mineralSets.size(); iSet++)
		for (size_t iMineral = 0; iMineral < mineralSets[iSet].size(); iMineral++)
			MeshRepository::getInstance()->get(mineralSets[iSet][iMineral]);
	std::vector<std::string> mineralParticles = {
		"Mineral_type0_particle.fbx",
		"Mineral_type1_particle.fbx" ,
		"Mineral_type2_particle.fbx" ,
		"Mineral_type3_particle.fbx"
	};
	for (size_t i = 0; i < mineralParticles.size(); i++)
		MeshRepository::getInstance()->get(mineralParticles[i]);
	MeshRepository::getInstance()->get("Mineral1.fbx");
	MeshRepository::getInstance()->get("Mineral2.fbx");

	//Power-ups
	MeshRepository::getInstance()->get("Geode_shell_0.fbx");
	MeshRepository::getInstance()->get("Geode_shell_1.fbx");
	MeshRepository::getInstance()->get("Geode_shell_2.fbx");
	MeshRepository::getInstance()->get("Geode_mineral_0.fbx");
	MeshRepository::getInstance()->get("powerup_cluster.fbx");
	MeshRepository::getInstance()->get("powerup_infGrapple.fbx");
	MeshRepository::getInstance()->get("powerup_quickpick.fbx");

	//Decor
	MeshRepository::getInstance()->get("wallMush_0_0.fbx");
	MeshRepository::getInstance()->get("wallMush_0_1.fbx");
	MeshRepository::getInstance()->get("hangplant_0.fbx");
	MeshRepository::getInstance()->get("hangplant_1.fbx");
	MeshRepository::getInstance()->get("mush_0_0.fbx");
	MeshRepository::getInstance()->get("mush_0_1.fbx");
	MeshRepository::getInstance()->get("mush_0_2.fbx");
	MeshRepository::getInstance()->get("mush_1_0.fbx");
	MeshRepository::getInstance()->get("mush_1_1.fbx");
	MeshRepository::getInstance()->get("mush_1_2.fbx");

	//Misc
	MeshRepository::getInstance()->get("Particle1.fbx");
	MeshRepository::getInstance()->get("Particle3.fbx");
	MeshRepository::getInstance()->get("Particle5.fbx");
	MeshRepository::getInstance()->get("Bank.fbx");
	MeshRepository::getInstance()->get("BankSpotlight.fbx");
	MeshRepository::getInstance()->get("chain.fbx");
	MeshRepository::getInstance()->get("inventory_bag_0.fbx");
	MeshRepository::getInstance()->get("inventory_bag_1.fbx");
	MeshRepository::getInstance()->get("inventory_bag_2.fbx");
	MeshRepository::getInstance()->get("Bag.fbx");
	MeshRepository::getInstance()->get("cube.fbx");
	MeshRepository::getInstance()->get("sphere.fbx");

	// Bug
	MeshRepository::getInstance()->get("bugHead.fbx");
	MeshRepository::getInstance()->get("bugBody.fbx");
	MeshRepository::getInstance()->get("bugTail.fbx");
	MeshRepository::getInstance()->get("bugLeg.fbx");
	MeshRepository::getInstance()->get("bugClaw.fbx");
}
