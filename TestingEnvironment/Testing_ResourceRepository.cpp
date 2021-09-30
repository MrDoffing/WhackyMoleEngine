#include "pch.h"
#include "CppUnitTest.h"

#include "ResourceRepository.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// Documentation: https://docs.microsoft.com/en-us/visualstudio/test/microsoft-visualstudio-testtools-cppunittestframework-api-reference?view=vs-2019

namespace TestingEnvironment
{
	class ResourceTest : public LoadableResource {
	private:
		bool _read(std::string path) {
			std::ifstream file;
			file.open(path);
			if (file.is_open()) {
				file >> data;
				file.close();
				return true;
			}
			return false;
		}
	public:
		int data = 0;
	};
	TEST_CLASS(ClassResourceRepository)
	{
	private:
		ResourceRepository<ResourceTest> m_rep = ResourceRepository<ResourceTest>("./");
	public:

		// CLASS SETUP
		TEST_CLASS_INITIALIZE(TestClassInit) {
			Logger::WriteMessage(" -- Class Init --\n");
		}
		TEST_CLASS_CLEANUP(TestClassCleanup) {
			Logger::WriteMessage(" -- Class Cleanup --\n");
		}

		// METHOD SETUP
		TEST_METHOD_INITIALIZE(TestMethodInit) {
			Logger::WriteMessage(" -- Method Init --\n");
		}
		TEST_METHOD_CLEANUP(TestMethodCleanup) {
			Logger::WriteMessage(" -- Method Cleanup --\n");
		}

		// UNIT TESTS
		TEST_METHOD(TestMethodGet)
		{
			Logger::WriteMessage("Method - Get\n");

			std::string filename = "ResourceRepositoryTestFile.txt";

			// create file
			std::ofstream file;
			file.open(filename);
			if (file.is_open()) {
				file << (int)5;
				file.close();
			}

			// get resource
			std::shared_ptr<ResourceTest> resource = m_rep.get(filename);

			Assert::IsTrue(resource.get() != nullptr);
			Assert::IsTrue(resource->data == 5);
		}
	};
}