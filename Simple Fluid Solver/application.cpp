#define VOLK_IMPLEMENTATION
#include <vulkan/vulkan.h>
#include <volk/volk.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vector>
#include <array>
#include <string>
#include <iostream>
#include <filesystem>
#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <slang/slang.h>
#include <slang/slang-com-ptr.h>


class Application
{
	private:
		void check(VkResult result, std::string message)
		{
			if (result != VK_SUCCESS)
			{
				std::cerr << message << std::endl;
				std::cerr << "Vulkan Error Message: " << result << std::endl;
				exit(result);
			}
		}

		void check(bool result, std::string message)
		{
			if (!result)
			{
				std::cerr << message << std::endl;
				exit(result);

			}
		}

		void checkSwapchain(VkResult result, std::string message)
		{
			if (result < VK_SUCCESS)
			{
				if (result == VK_ERROR_OUT_OF_DATE_KHR)
				{
					// TODO
				}
			}
		}
	public:
		void initInstance()
		{
			check(SDL_Init(SDL_INIT_VIDEO), "Unable to initialize SDL");
			check(SDL_Vulkan_LoadLibrary(NULL), "Unable to load Vulkan loader library");
			volkInitialize();

			VkApplicationInfo appInfo
			{
				.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
				.pApplicationName = "Simple Fluid Simulator",
				.apiVersion = VK_API_VERSION_1_3
			};
			// TODO
		}

		void init()
		{
			initInstance();
		}
};