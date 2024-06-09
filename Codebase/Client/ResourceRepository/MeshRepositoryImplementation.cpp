#include "pch.h"
#include "MeshRepositoryImplementation.h"
#include "FbxLoader.h"

ResourcePtr MeshRepositoryImplementation::loadResource(std::string path)
{
	Mesh* dataPtr = new Mesh();
	bool success = FbxLoader::load(*dataPtr, path);
	if (!success) {
		delete dataPtr;
		dataPtr = nullptr;
	}
	return dataPtr;
}

void MeshRepositoryImplementation::preloadMeshes()
{
	//m_preloadThread = std::make_shared<std::thread>(&MeshRepositoryImplementation::meshPreloader, this);
	meshPreloader();
}

void MeshRepositoryImplementation::waitForPreload()
{
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

void MeshRepositoryImplementation::abortPreload()
{
	m_runPreloadThread = false;
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

MeshRepositoryImplementation::MeshRepositoryImplementation() : ResourceRepository("Mesh", MESH_PATH)
{

}

MeshRepositoryImplementation::~MeshRepositoryImplementation()
{
	if (m_preloadThread != nullptr)
		m_preloadThread->detach();
}

void MeshRepositoryImplementation::meshPreloader()
{
	std::vector<std::string> meshList;
	
	//Equipment
	meshList.push_back("PickaxeAnimated.fbx");
	meshList.push_back("PickaxeGoldAnimated.fbx");
	meshList.push_back("grapplingHookAnimated.fbx");
	meshList.push_back("rope.fbx");
	meshList.push_back("grapplinghook_gold.fbx");
	meshList.push_back("Bomb.fbx");
	meshList.push_back("Bomb_fuse.fbx");
	meshList.push_back("bomb_cluster.fbx");
	meshList.push_back("Firework.fbx");

	//Minerals
	std::vector<std::vector<std::string>> mineralSets = {
		{"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		{"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		{"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		{"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
	};
	for (size_t iSet = 0; iSet < mineralSets.size(); iSet++)
		for (size_t iMineral = 0; iMineral < mineralSets[iSet].size(); iMineral++)
			meshList.push_back(mineralSets[iSet][iMineral]);
	std::vector<std::string> mineralParticles = {
		"Mineral_type0_particle.fbx",
		"Mineral_type1_particle.fbx" ,
		"Mineral_type2_particle.fbx" ,
		"Mineral_type3_particle.fbx"
	};
	for (size_t i = 0; i < mineralParticles.size(); i++)
		meshList.push_back(mineralParticles[i]);
	meshList.push_back("Mineral1.fbx");
	meshList.push_back("Mineral2.fbx");

	//Power-ups
	meshList.push_back("Geode_shell_0.fbx");
	meshList.push_back("Geode_shell_1.fbx");
	meshList.push_back("Geode_shell_2.fbx");
	meshList.push_back("Geode_mineral_0.fbx");
	meshList.push_back("powerup_cluster.fbx");
	meshList.push_back("powerup_infGrapple.fbx");
	meshList.push_back("powerup_quickpick.fbx");
	meshList.push_back("powerup_scanEnemy.fbx");

	//Decor
	meshList.push_back("wallMush_0_0.fbx");
	meshList.push_back("wallMush_0_1.fbx");
	meshList.push_back("hangplant_0.fbx");
	meshList.push_back("hangplant_1.fbx");
	meshList.push_back("mush_0_0.fbx");
	meshList.push_back("mush_0_1.fbx");
	meshList.push_back("mush_0_2.fbx");
	meshList.push_back("mush_1_0.fbx");
	meshList.push_back("mush_1_1.fbx");
	meshList.push_back("mush_1_2.fbx");

	//Misc
	meshList.push_back("Particle1.fbx");
	meshList.push_back("Particle2.fbx");
	meshList.push_back("Particle3.fbx");
	meshList.push_back("Particle4.fbx");
	meshList.push_back("Particle5.fbx");
	meshList.push_back("Bank.fbx");
	meshList.push_back("BankSpotlight.fbx");
	meshList.push_back("chain.fbx");
	meshList.push_back("inventory_bag_0.fbx");
	meshList.push_back("inventory_bag_1.fbx");
	meshList.push_back("inventory_bag_2.fbx");
	meshList.push_back("Bag.fbx");
	meshList.push_back("cube.fbx");
	meshList.push_back("sphere.fbx");

	// Bug
	meshList.push_back("bugHead.fbx"); // TODO fix Worm class to not load fbx after death. (is animation)
	meshList.push_back("bugBody.fbx");
	meshList.push_back("bugTail.fbx");
	meshList.push_back("bugLeg.fbx");
	meshList.push_back("bugClaw.fbx");

	for (int i = 0; i < meshList.size() && m_runPreloadThread; i++)
	{
		get(meshList[i], false);
	}
}
