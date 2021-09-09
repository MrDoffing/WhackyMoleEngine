#include "pch.h"
#include "CppUnitTest.h"

#include "CullingTrees.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// Documentation: https://docs.microsoft.com/en-us/visualstudio/test/microsoft-visualstudio-testtools-cppunittestframework-api-reference?view=vs-2019

namespace TestingEnvironment
{
	TEST_CLASS(TestClass)
	{
	private:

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
		TEST_METHOD(TestMethod1)
		{
			Logger::WriteMessage("Method - TestMethod1\n");
			Assert::IsTrue(true);
		}
	};
}