#include "pch.h"
#include "CppUnitTest.h"

#include "CullingTrees.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace TestingEnvironment
{
	TEST_CLASS(TestingEnvironment)
	{
		Octree<int>* m_octree = nullptr;
	public:

		// CLASS SETUP
		TEST_CLASS_INITIALIZE(TestClassInit) {

		}
		TEST_CLASS_CLEANUP(TestClassCleanup) {
			
		}

		// METHOD SETUP
		TEST_METHOD_INITIALIZE(TestMethodInit) {
			m_octree = new Octree<int>();
		}
		TEST_METHOD_CLEANUP(TestMethodCleanup) {
			delete m_octree;
		}

		// UNIT TESTS
		TEST_METHOD(TestMethod1)
		{
			Logger::WriteMessage("Culling");
			m_octree->initilize(DirectX::BoundingBox(float3(), float3()), 1, 1, 0);

			float4x4 perspective = DirectX::XMMatrixPerspectiveFovLH(DirectX::XM_PI / 2, 1, 1, 10);
			float4x4 translation = DirectX::XMMatrixTranslation(10, 0, 0);
			float4x4 rotation = XMMatrixLookToLH(float3(0, 0, 0), float3(0, 0, -1), float3(0, 1, 0));
			DirectX::BoundingFrustum bf(perspective);
			bf.Transform(bf, rotation);
			bf.Transform(bf, translation);

			Octree<int> tree = Octree<int>();
			tree.initilize(DirectX::BoundingBox(float3(), float3()), 1, 1);
			int element1 = 69, element2 = 420;
			tree.add(DirectX::BoundingBox(float3(1.f), float3(0.9f)), element1, true);
			tree.add(DirectX::BoundingBox(float3(-1.f), float3(0.9f)), element2, true);
			tree.updateElement(0, DirectX::BoundingBox(float3(1, -1, 1), float3(0.9f)), false);
			std::vector<int*> arr;
			tree.cullElements(bf, arr);

			Assert::IsTrue(arr.size() > 0);

		}
	};
}
