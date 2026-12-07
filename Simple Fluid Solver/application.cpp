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
					updateSwapchain = true;
					return;
				}
			}
		}

		// TODO: move above functions
		// Instance
		VkInstance instance{ VK_NULL_HANDLE };

		// Device
		uint32_t deviceIndex{ 0 }; // Change to set graphics physical device
		VkDevice device{ VK_NULL_HANDLE };
		VkQueue queue{ VK_NULL_HANDLE };

		// VMA
		VmaAllocator allocator{ VK_NULL_HANDLE };

		// Window/surface
		// Swapchain
		updateSwapchain = false;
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

			uint32_t instanceExtensionsCount{ 0 };
			char const* const* instanceExtensions{ SDL_Vulkan_GetInstanceExtensions(&instanceExtensionsCount) };

			VkInstanceCreateInfo instanceInfo
			{
				.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
				.pApplicationInfo = &appInfo,
				.enabledExtensionCount = instanceExtensionsCount,
				.ppEnabledExtensionNames = instanceExtensions
			};

			check(vkCreateInstance(&instanceInfo, nullptr, &instance));
			volkLoadInstance(instance);
		}

		void initDevice()
		{
			// Physical device
			uint32_t deviceCount{ 0 };
			check(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr));
			std::vector<VkPhysicalDevice> devices(deviceCount);
			check(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()));

			assert(deviceIndex < deviceCount);

			VkPhysicalDeviceProperties2 deviceProperties{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
			vkGetPhysicalDeviceProperties2(devices[deviceIndex], &deviceProperties);
			std::cout << "Selected device: " << deviceProperties.properties.deviceName << std::endl;

			// Find a queue family for graphics
			uint32_t queueFamilyCount{ 0 };
			vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, nullptr);
			std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
			vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, queueFamilies.data());

			uint32_t queueFamilyIndex{ 0 };
			for (size_t i = 0; i < queueFamilies.size(); i++)
			{
				if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
				{
					queueFamilyIndex = i;
					break;
				}
			}
			check(SDL_Vulkan_GetPresentationSupport(instance, devices[deviceIndex], queueFamilyIndex));

			// Logical device
			// TODO: might not need all features for bounding box and billboard rendering (or might need more)
			const float queuePriorities{ 1.0f };
			VkDeviceQueueCreateInfo queueInfo
			{
				.sType = VK_STRUCTURE_TYPE_QUEUE_CREATE_INFO,
				.queueFamilyIndex = queueFamilyIndex,
				.queueCount = 1,
				.pQueuePriorities = &queuePriorities
			};
			VkPhysicalDeviceVulkan12Features enabledVk12Features
			{
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
				.descriptorIndexing = true,
				.shaderSampledImageArrayNonUniformIndexing = true,
				.descriptorBindingVariableDescriptorCount = true,
				.runtimeDescriptorArray = true,
				.bufferDeviceAddress = true
			};
			VkPhysicalDeviceVulkan13Features enabledVk13Features
			{
				.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
				.pNext = &enabledVk12Features,
				.synchronization2 = true,
				.dynamicRendering = true
			};
			VkPhysicalDeviceFeatures enabledVk10Features
			{
				.samplerAnisotropy = VK_TRUE
			};
			const std::vector<const char*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
			VkDeviceCreateInfo deviceInfo
			{
				.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
				.pNext = &enabledVk13Features,
				.queueCreateInfoCount = 1,
				.pQueueCreateInfos = &queueInfo,
				.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
				.ppEnabledExtensionNames = deviceExtensions.data(),
				.pEnabledFeatures = &enabledVk10Features
			};

			check(vkCreateDevice(devices[deviceIndex], &deviceInfo, nullptr, &device));
			vkGetDeviceQueue(device, queueFamily, 0, &queue);
		}

		initVMA()
		{
			VmaVulkanFunctions vkFunctions
			{
				.vkGetInstanceProcAddr = vkGetInstanceProcAddr,
				.vkGetDeviceProcAddr = vkGetDeviceProcAddr,
				.vkCreateImage = vkCreateImage
			};
			VmaAllocatorCreateInfo allocatorInfo
			{
				.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
				.physicalDevice = devices[deviceIndex],
				.device = device,
				.pVulkanFunctions = &vkFunctions,
				.instance = instance
			};

			check(vmaCreateAllocator(&allocatorInfo, &allocator));
		}

		void initWindow()
		{
			// TODO
		}

		void init()
		{
			initInstance();
			initDevice();
			initVMA();
			initWindow();
		}
};
