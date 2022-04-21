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
	m_preloadThread1 = std::make_shared<std::thread>(&MeshRepository::meshPreloader1, this);
	m_preloadThread2 = std::make_shared<std::thread>(&MeshRepository::meshPreloader2, this);
	m_preloadThread3 = std::make_shared<std::thread>(&MeshRepository::meshPreloader3, this);
	m_preloadThread4 = std::make_shared<std::thread>(&MeshRepository::meshPreloader4, this);
	m_preloadThread5 = std::make_shared<std::thread>(&MeshRepository::meshPreloader5, this);
}

void MeshRepository::waitForPreload()
{
	if (m_preloadThread1 != nullptr)
	{
		m_preloadThread1->join();
		m_preloadThread1.reset();
	}
	if (m_preloadThread2 != nullptr)
	{
		m_preloadThread2->join();
		m_preloadThread2.reset();
	}
	if (m_preloadThread3 != nullptr)
	{
		m_preloadThread3->join();
		m_preloadThread3.reset();
	}
	if (m_preloadThread4 != nullptr)
	{
		m_preloadThread4->join();
		m_preloadThread4.reset();
	}
	if (m_preloadThread5 != nullptr)
	{
		m_preloadThread5->join();
		m_preloadThread5.reset();
	}
}

MeshRepository::MeshRepository() : ResourceRepository<MeshResource>("Mesh", MESH_PATH)
{
	
}

MeshRepository::~MeshRepository()
{
	if (m_preloadThread1 != nullptr)
		m_preloadThread1->detach();
	if (m_preloadThread2 != nullptr)
		m_preloadThread2->detach();
	if (m_preloadThread3 != nullptr)
		m_preloadThread3->detach();
	if (m_preloadThread4 != nullptr)
		m_preloadThread4->detach();
	if (m_preloadThread5 != nullptr)
		m_preloadThread5->detach();
}

void MeshRepository::meshPreloader1()
{
	MeshRepository::getInstance()->get("pickaxe_gold.fbx");
	MeshRepository::getInstance()->get("grapplinghook_gold.fbx");
	MeshRepository::getInstance()->get("grapplinghook.fbx");
	MeshRepository::getInstance()->get("Bomb.fbx");
	MeshRepository::getInstance()->get("Bomb_fuse.fbx");
	MeshRepository::getInstance()->get("bomb_cluster.fbx");
	MeshRepository::getInstance()->get("Bag.fbx");
	MeshRepository::getInstance()->get("Particle1.fbx");
}

void MeshRepository::meshPreloader2()
{
	std::vector<std::vector<std::string>> mineralSets = {
		{"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		{"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		{"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		{"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
	};
	for (size_t iSet = 0; iSet < mineralSets.size(); iSet++)
		for (size_t iMineral = 0; iMineral < mineralSets[iSet].size(); iMineral++)
			MeshRepository::getInstance()->get(mineralSets[iSet][iMineral]);
}

void MeshRepository::meshPreloader3()
{
	std::vector<std::string> mineralParticles = {
		"Mineral_type0_particle.fbx",
		"Mineral_type1_particle.fbx" ,
		"Mineral_type2_particle.fbx" ,
		"Mineral_type3_particle.fbx"
	};
	for (size_t i = 0; i < mineralParticles.size(); i++)
		MeshRepository::getInstance()->get(mineralParticles[i]);
}

void MeshRepository::meshPreloader4()
{
	MeshRepository::getInstance()->get("Mineral1.fbx");
	MeshRepository::getInstance()->get("Mineral2.fbx");
	MeshRepository::getInstance()->get("Bank.fbx");
	MeshRepository::getInstance()->get("BankSpotlight.fbx");
	MeshRepository::getInstance()->get("Pickaxe.fbx");
	MeshRepository::getInstance()->get("Geode_shell_0.fbx");
	MeshRepository::getInstance()->get("Geode_shell_1.fbx");
	MeshRepository::getInstance()->get("Geode_shell_2.fbx");
	MeshRepository::getInstance()->get("Geode_mineral_0.fbx");
	MeshRepository::getInstance()->get("Pickaxe.fbx");
}

void MeshRepository::meshPreloader5()
{
	MeshRepository::getInstance()->get("powerup_cluster.fbx");
	MeshRepository::getInstance()->get("powerup_infGrapple.fbx");
	MeshRepository::getInstance()->get("powerup_quickpick.fbx");
	MeshRepository::getInstance()->get("inventory_bag_0.fbx");
	MeshRepository::getInstance()->get("inventory_bag_1.fbx");
	MeshRepository::getInstance()->get("inventory_bag_2.fbx");
}
