#define VOLK_IMPLEMENTATION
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
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <slang/slang.h>
#include <slang/slang-com-ptr.h>

#include "simulator.h"

struct ShaderData
{
	glm::mat4 projection;
	glm::mat4 view;
	glm::mat4 rotation;

	int xMin;
	int xMax;
	int yMin;
	int yMax;
	int zMin;
	int zMax;
} shaderData{};
struct ShaderDataBuffer
{
	VmaAllocation allocation{ VK_NULL_HANDLE };
	VmaAllocationInfo allocationInfo{};
	VkBuffer buffer{ VK_NULL_HANDLE };
	VkDeviceAddress deviceAddress{};
};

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

				std::cerr << message << std::endl;
				exit(result);
			}
		}

		// Instance
		VkInstance instance{ VK_NULL_HANDLE };

		// Device
		uint32_t deviceIndex{ 0 }; // Change to set graphics physical device
		std::vector<VkPhysicalDevice> devices;
		VkDevice device{ VK_NULL_HANDLE };
		VkQueue queue{ VK_NULL_HANDLE };
		uint32_t queueFamilyIndex{ 0 };

		// VMA
		VmaAllocator allocator{ VK_NULL_HANDLE };

		// Window/surface
		SDL_Window* window;
		VkSurfaceKHR surface{ VK_NULL_HANDLE };
		glm::ivec2 windowSize{};

		// Swapchain
		VkSurfaceCapabilitiesKHR surfaceCapabilities{};
		VkSwapchainCreateInfoKHR swapchainInfo;

		bool updateSwapchain = false;

		VkSwapchainKHR swapchain{ VK_NULL_HANDLE };

		uint32_t imageCount{ 0 };

		std::vector<VkImage> swapchainImages;
		std::vector<VkImageView> swapchainImageViews;

		static const uint32_t maxFramesInFlight{ 2 };

		const VkFormat imageFormat{ VK_FORMAT_B8G8R8A8_SRGB };
		VkFormat depthFormat{ VK_FORMAT_UNDEFINED };

		// Descriptor set layout
		VkDescriptorSetLayout descriptorSetLayout;

		// Vertex buffers
		VkDeviceSize vBufferSize;
		VkDeviceSize boundsVertexBufferSize;
		VkDeviceSize boundsIndexBufferSize;

		VkDeviceSize vertexCount;

		std::array<VkBuffer, maxFramesInFlight> vTempBuffers;
		std::array<VmaAllocation, maxFramesInFlight> vTempBufferAllocations;
		std::array<VmaAllocationInfo, maxFramesInFlight> vTempBufferAllocationProperties;

		std::array<VkBuffer, maxFramesInFlight> vBuffers;
		std::array<VmaAllocation, maxFramesInFlight> vBufferAllocations;

		VkBuffer boundsBuffer{ VK_NULL_HANDLE };
		VmaAllocation boundsBufferAllocation{ VK_NULL_HANDLE };

		// Depth image
		VkImageCreateInfo depthImageInfo;
		VkImage depthImage;
		VmaAllocation depthImageAllocation;
		VkImageView depthImageView;

		// Shader data
		std::array<ShaderDataBuffer, maxFramesInFlight> shaderDataBuffers;

		std::array<VkBuffer, maxFramesInFlight> cellPositionBuffers;
		std::array<VmaAllocation, maxFramesInFlight> cellPositionBufferAllocations;
		std::array<VmaAllocationInfo, maxFramesInFlight> cellPositionBufferAllocationProperties{};
		std::array<VkDescriptorBufferInfo, maxFramesInFlight> cellPositionDescriptorBufferInfo;

		std::array<VkBuffer, maxFramesInFlight> cellTypeBuffers;
		std::array<VmaAllocation, maxFramesInFlight> cellTypeBufferAllocations;
		std::array<VmaAllocationInfo,maxFramesInFlight> cellTypeBufferAllocationProperties{};
		std::array<VkDescriptorBufferInfo, maxFramesInFlight> cellTypeDescriptorBufferInfo;

		// Sync objects
		VkSemaphoreCreateInfo semaphoreInfo;

		std::array<VkFence, maxFramesInFlight> fences;
		std::array<VkSemaphore, maxFramesInFlight> imageAcquiredSemaphores;
		std::vector<VkSemaphore> renderCompleteSemaphores;

		// Command pool objects
		VkCommandPool commandPool{ VK_NULL_HANDLE };
		std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers{};

		// Shader
		Slang::ComPtr<slang::IGlobalSession> slangGlobalSession;
		VkShaderModule pointsShaderModule{ VK_NULL_HANDLE };
		VkShaderModule linesShaderModule{ VK_NULL_HANDLE };

		// Pipeline
		VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
		VkPipeline pointsPipeline{ VK_NULL_HANDLE };
		VkPipeline linesPipeline{ VK_NULL_HANDLE };

		// Render loop
		uint32_t frameIndex{ 0 };
		uint32_t imageIndex{ 0 };

		glm::vec3 cameraPosition{ 0.0f, 0.0f, -6.0f };
		glm::vec3 cameraRotation{ 0.0f, 0.0f, 0.0f };

		// Simulator
		Simulator* simulator;

		// Controls
		bool simulatorPaused = false;
		bool showCells = false;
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

			uint32_t SDLinstanceExtensionsCount{ 0 };
			char const* const* SDLinstanceExtensions{ SDL_Vulkan_GetInstanceExtensions(&SDLinstanceExtensionsCount) };
			check(SDLinstanceExtensions, "Unable to get instance extensions for SDL3");

			uint32_t instanceExtensionsCount = SDLinstanceExtensionsCount + 1;
			const char** instanceExtensions = static_cast<const char**>(SDL_malloc(instanceExtensionsCount * sizeof(const char*)));
			instanceExtensions[0] = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME;
			SDL_memcpy(&instanceExtensions[1], SDLinstanceExtensions, SDLinstanceExtensionsCount * sizeof(const char*));

			VkInstanceCreateInfo instanceInfo
			{
				.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
				.pApplicationInfo = &appInfo,
				.enabledExtensionCount = instanceExtensionsCount,
				.ppEnabledExtensionNames = instanceExtensions
			};

			check(vkCreateInstance(&instanceInfo, nullptr, &instance), "Unable to create Vulkan instance");
			volkLoadInstance(instance);
		}

		void initDevice()
		{
			// Physical device
			uint32_t deviceCount{ 0 };
			check(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr), "Unable to fetch physical device count");
			devices.resize(deviceCount);
			check(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()), "Unable to fetch physical devices");

			assert(deviceIndex < deviceCount);

			VkPhysicalDeviceProperties2 deviceProperties{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
			vkGetPhysicalDeviceProperties2(devices[deviceIndex], &deviceProperties);
			std::cout << "Selected device: " << deviceProperties.properties.deviceName << std::endl;

			// Find a queue family for graphics
			uint32_t queueFamilyCount{ 0 };
			vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, nullptr);
			std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
			vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex], &queueFamilyCount, queueFamilies.data());

			for (size_t i = 0; i < queueFamilies.size(); i++)
			{
				if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
				{
					queueFamilyIndex = i;
					break;
				}
			}
			check(SDL_Vulkan_GetPresentationSupport(instance, devices[deviceIndex], queueFamilyIndex), "Unable to check device for presentation support");

			// Logical device
			// TODO: might not need all features for bounding box and billboard rendering (or might need more)
			const float queuePriorities{ 1.0f };
			VkDeviceQueueCreateInfo queueInfo
			{
				.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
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
			const std::vector<const char*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME };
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

			check(vkCreateDevice(devices[deviceIndex], &deviceInfo, nullptr, &device), "Unable to create Vulkan logical device");
			vkGetDeviceQueue(device, queueFamilyIndex, 0, &queue);
		}

		void loadExtensions()
		{
			vkCmdPushDescriptorSetKHR = (PFN_vkCmdPushDescriptorSetKHR)vkGetDeviceProcAddr(device, "vkCmdPushDescriptorSetKHR");
			check(vkCmdPushDescriptorSetKHR, "Unable to find function pointer for vkCmdPushDescriptorSetKHR");

			PFN_vkGetPhysicalDeviceProperties2KHR vkGetPhysicalDeviceProperties2KHR = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2KHR>(vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties2KHR"));
			check(vkGetPhysicalDeviceProperties2KHR, "Unable to find function pointer for vkGetPhysicalDeviceProperties2KHR");
		}

		void initVMA()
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

			check(vmaCreateAllocator(&allocatorInfo, &allocator), "Unable to create VMA allocator");
		}

		void initWindow()
		{
			window = SDL_CreateWindow("Simple Fluid Simulator", 1280u, 720u, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED);
			assert(window);

			check(SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface), "Unable to create SDL surface");
			check(SDL_GetWindowSize(window, &windowSize.x, &windowSize.y), "Unable to fetch SDL window size");
		}

		void initSwapchain()
		{
			VkSurfaceCapabilitiesKHR surfaceCapabilities{};
			check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex], surface, &surfaceCapabilities), "Unable to fetch physical device surface capabilities");
			VkExtent2D swapchainExtent{ surfaceCapabilities.currentExtent };
			if (surfaceCapabilities.currentExtent.width == 0xFFFFFFFF)
			{
				swapchainExtent = { .width = static_cast<uint32_t>(windowSize.x), .height = static_cast<uint32_t>(windowSize.y) };
			}

			swapchainInfo = {
				.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
				.surface = surface,
				.minImageCount = surfaceCapabilities.minImageCount,
				.imageFormat = imageFormat,
				.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR,
				.imageExtent{ .width = swapchainExtent.width, .height = swapchainExtent.height },
				.imageArrayLayers = 1,
				.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
				.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
				.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
				.presentMode = VK_PRESENT_MODE_FIFO_KHR
			};

			check(vkCreateSwapchainKHR(device, &swapchainInfo, nullptr, &swapchain), "Unable to create Vulkan swapchain");

			// Color/main images
			check(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr), "Unable to fetch swapchain image count");
			swapchainImages.resize(imageCount);
			check(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapchainImages.data()), "Unable to fetch swapchain images");
			
			swapchainImageViews.resize(imageCount);
			for (auto i = 0; i < imageCount; i++)
			{
				VkImageViewCreateInfo viewInfo
				{
					.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.image = swapchainImages[i],
					.viewType = VK_IMAGE_VIEW_TYPE_2D,
					.format = imageFormat,
					.subresourceRange
					{
						.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
						.levelCount = 1,
						.layerCount = 1
					}
				};

				check(vkCreateImageView(device, &viewInfo, nullptr, &swapchainImageViews[i]), "Unable to create color image view");
			}

			// Depth images
			std::vector<VkFormat> depthFormatList{ VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT };
			for (VkFormat& format : depthFormatList)
			{
				VkFormatProperties2 formatProperties{ .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2 };
				vkGetPhysicalDeviceFormatProperties2(devices[deviceIndex], format, &formatProperties);

				if (formatProperties.formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
				{
					depthFormat = format;
					break;
				}
			}
			assert(depthFormat != VK_FORMAT_UNDEFINED);

			depthImageInfo = {
				.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
				.imageType = VK_IMAGE_TYPE_2D,
				.format = depthFormat,
				.extent
				{
					.width = static_cast<uint32_t>(windowSize.x),
					.height = static_cast<uint32_t>(windowSize.y),
					.depth = 1
				},
				.mipLevels = 1,
				.arrayLayers = 1,
				.samples = VK_SAMPLE_COUNT_1_BIT,
				.tiling = VK_IMAGE_TILING_OPTIMAL,
				.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
				.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
			};

			VmaAllocationCreateInfo allocationInfo
			{
				.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
				.usage = VMA_MEMORY_USAGE_AUTO
			};
			check(vmaCreateImage(allocator, &depthImageInfo, &allocationInfo, &depthImage, &depthImageAllocation, nullptr), "Unable to create depth image");

			VkImageViewCreateInfo depthViewInfo
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.image = depthImage,
				.viewType = VK_IMAGE_VIEW_TYPE_2D,
				.format = depthFormat,
				.subresourceRange
				{
					.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
					.levelCount = 1,
					.layerCount = 1
				}
			};
			check(vkCreateImageView(device, &depthViewInfo, nullptr, &depthImageView), "Unable to create depth image view");
		}

		void initDescriptorSetLayout()
		{
			std::array<VkDescriptorSetLayoutBinding, 2> descriptorSetLayoutBindings{};

			descriptorSetLayoutBindings[0].binding = 0;
			descriptorSetLayoutBindings[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			descriptorSetLayoutBindings[0].descriptorCount = 1;
			descriptorSetLayoutBindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

			descriptorSetLayoutBindings[1].binding = 1;
			descriptorSetLayoutBindings[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			descriptorSetLayoutBindings[1].descriptorCount = 1;
			descriptorSetLayoutBindings[1].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

			VkDescriptorSetLayoutCreateInfo descriptorSetLayoutInfo
			{
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
				.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT,
				.bindingCount = static_cast<uint32_t>(descriptorSetLayoutBindings.size()),
				.pBindings = descriptorSetLayoutBindings.data()
			};

			check(vkCreateDescriptorSetLayout(device, &descriptorSetLayoutInfo, nullptr, &descriptorSetLayout), "Unable to create descriptor set layout");
		}

		void allocateBuffers()
		{
			int xMin = simulator->xMin;
			int xMax = simulator->xMax;
			int yMin = simulator->yMin;
			int yMax = simulator->yMax;
			int zMin = simulator->zMin;
			int zMax = simulator->zMax;

			int h = simulator->h;

			// Bounds buffer
			std::vector<glm::vec3> boundsVertices
			{
				{ 0.0, 0.0, 0.0 }, { h, 0.0, 0.0 },
				{ 0.0 * h, h, 0.0 }, { h, h, 0.0 },
				{ 0.0 * h, 0.0, h }, { h, 0.0, h },
				{ 0.0, h, h }, { h, h, h },
			};

			std::vector<uint16_t> boundsIndices
			{
				0, 1, 2, 3, 4, 5, 6, 7,
				0, 2, 1, 3, 4, 6, 5, 7,
				0, 4, 1, 5, 2, 6, 3, 7
			};

			boundsVertexBufferSize = { sizeof(glm::vec3) * boundsVertices.size() };
			boundsIndexBufferSize = { sizeof(uint16_t) * boundsIndices.size() };

			VkBufferCreateInfo boundsBufferInfo
			{
				.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
				.size = boundsVertexBufferSize + boundsIndexBufferSize,
				.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
			};

			VmaAllocationCreateInfo boundsBufferAllocationInfo
			{
				.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
				.usage = VMA_MEMORY_USAGE_AUTO
			};

			VmaAllocationInfo boundsBufferAllocationProperties{};

			check(vmaCreateBuffer(allocator, &boundsBufferInfo, &boundsBufferAllocationInfo, &boundsBuffer, &boundsBufferAllocation, &boundsBufferAllocationProperties), "Unable to create bounds buffer");

			memcpy(boundsBufferAllocationProperties.pMappedData, boundsVertices.data(), boundsVertexBufferSize);
			memcpy(((char*)boundsBufferAllocationProperties.pMappedData) + boundsVertexBufferSize, boundsIndices.data(), boundsIndexBufferSize);

			vBufferSize = { sizeof(MarkerParticle) * simulator->markerParticles.size() };
			vertexCount = { simulator->markerParticles.size() };

			for (auto i = 0; i < maxFramesInFlight; i++)
			{
				// Staging buffer
				VkBufferCreateInfo tempBufferInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.size = vBufferSize,
					.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT
				};

				VmaAllocationCreateInfo tempBufferAllocationInfo
				{
					.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
					.usage = VMA_MEMORY_USAGE_AUTO
				};

				check(vmaCreateBuffer(allocator, &tempBufferInfo, &tempBufferAllocationInfo, &vTempBuffers[i], &vTempBufferAllocations[i], &vTempBufferAllocationProperties[i]), "Unable to create vertex staging buffer");

				// Vertex buffer
				VkBufferCreateInfo vBufferInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.size = vBufferSize,
					.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT
				};

				VmaAllocationCreateInfo vBufferAllocationInfo
				{
					.flags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
					.usage = VMA_MEMORY_USAGE_AUTO
				};
				VmaAllocationInfo vBufferAllocationProperties{};

				check(vmaCreateBuffer(allocator, &vBufferInfo, &vBufferAllocationInfo, &vBuffers[i], &vBufferAllocations[i], &vBufferAllocationProperties), "Unable to create vertex buffer");

				// Shader data buffer
				VkBufferCreateInfo uBufferInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.size = sizeof(ShaderData),
					.usage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
				};

				VmaAllocationCreateInfo uBufferAllocationInfo
				{
					.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
					.usage = VMA_MEMORY_USAGE_AUTO
				};

				check(vmaCreateBuffer(allocator, &uBufferInfo, &uBufferAllocationInfo, &shaderDataBuffers[i].buffer, &shaderDataBuffers[i].allocation, &shaderDataBuffers[i].allocationInfo), "Unable to allocate shader data buffer");

				VkBufferDeviceAddressInfo uBufferBdaInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
					.buffer = shaderDataBuffers[i].buffer
				};
				shaderDataBuffers[i].deviceAddress = vkGetBufferDeviceAddress(device, &uBufferBdaInfo);

				// Push descriptor buffer for cell instance positions
				VkBufferCreateInfo cellPositionBufferInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.size = sizeof(glm::ivec3) * (xMax - xMin) * (yMax - yMin) * (zMax - zMin),
					.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
				};

				VmaAllocationCreateInfo cellPositionBufferAllocationInfo
				{
					.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
					.usage = VMA_MEMORY_USAGE_AUTO
				};

				check(vmaCreateBuffer(allocator, &cellPositionBufferInfo, &cellPositionBufferAllocationInfo, &cellPositionBuffers[i], &cellPositionBufferAllocations[i], &cellPositionBufferAllocationProperties[i]), "Unable to allocate cell position buffer");

				// Push descriptor buffer for cell instance types
				VkBufferCreateInfo cellTypeBufferInfo
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.size = sizeof(uint32_t) * (xMax - xMin) * (yMax - yMin) * (zMax - zMin),
					.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
				};

				VmaAllocationCreateInfo cellTypeBufferAllocationInfo
				{
					.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
					.usage = VMA_MEMORY_USAGE_AUTO
				};

				check(vmaCreateBuffer(allocator, &cellTypeBufferInfo, &cellTypeBufferAllocationInfo, &cellTypeBuffers[i], &cellTypeBufferAllocations[i], &cellTypeBufferAllocationProperties[i]), "Unable to allocate cell type buffer");

				// Create descriptor buffer info objects
				cellPositionDescriptorBufferInfo[i] = {
					.buffer = cellPositionBuffers[i],
					.offset = 0,
					.range = VK_WHOLE_SIZE
				};

				cellTypeDescriptorBufferInfo[i] = {
					.buffer = cellTypeBuffers[i],
					.offset = 0,
					.range = VK_WHOLE_SIZE
				};
			}

			shaderData.xMin = xMin;
			shaderData.xMax = xMax;
			shaderData.yMin = yMin;
			shaderData.yMax = yMax;
			shaderData.zMin = zMin;
			shaderData.zMax = zMax;
		}

		void initSyncObjects()
		{
			semaphoreInfo = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
			VkFenceCreateInfo fenceInfo{ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT };

			for (auto i = 0; i < maxFramesInFlight; i++) {
				check(vkCreateFence(device, &fenceInfo, nullptr, &fences[i]), "Unable to create fence for acquiring image");
				check(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &imageAcquiredSemaphores[i]), "Unable to create semaphore to signal acquired image");
			}

			renderCompleteSemaphores.resize(swapchainImages.size());

			for (auto& semaphore : renderCompleteSemaphores) {
				check(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &semaphore), "Unable to create semaphore to signal render completion");
			}
		}

		void initCommandPool()
		{
			VkCommandPoolCreateInfo commandPoolInfo
			{
				.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
				.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
				.queueFamilyIndex = queueFamilyIndex
			};
			check(vkCreateCommandPool(device, &commandPoolInfo, nullptr, &commandPool), "Unable to create command pool");

			VkCommandBufferAllocateInfo commandBufferAllocationInfo
			{
				.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
				.commandPool = commandPool,
				.commandBufferCount = maxFramesInFlight
			};
			check(vkAllocateCommandBuffers(device, &commandBufferAllocationInfo, commandBuffers.data()), "Unable to allocate command buffers");
		}

		void initShader()
		{
			// Initialize Slang shader compiler
			slang::createGlobalSession(slangGlobalSession.writeRef());
			auto slangTargets
			{ std::to_array<slang::TargetDesc>({ { .format{ SLANG_SPIRV }, .profile{ slangGlobalSession->findProfile("spirv_1_4") } } }) };
			auto slangOptions{ std::to_array<slang::CompilerOptionEntry>({ { slang::CompilerOptionName::EmitSpirvDirectly,{ slang::CompilerOptionValueKind::Int, 1 } } }) };
			slang::SessionDesc slangSessionDesc
			{ 
				.targets{ slangTargets.data() }, 
				.targetCount{ SlangInt(slangTargets.size()) }, 
				.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR, 
				.compilerOptionEntries{ slangOptions.data() }, 
				.compilerOptionEntryCount{ uint32_t(slangOptions.size()) } 
			};

			// Load shaders
			Slang::ComPtr<slang::ISession> slangSession;
			slangGlobalSession->createSession(slangSessionDesc, slangSession.writeRef());
			Slang::ComPtr<slang::IModule> pointsSlangModule{ slangSession->loadModuleFromSource("point cloud", "assets/pointsShader.slang", nullptr, nullptr) };
			Slang::ComPtr<slang::IModule> linesSlangModule{ slangSession->loadModuleFromSource("lines", "assets/linesShader.slang", nullptr, nullptr) };

			// Compile points shader
			Slang::ComPtr<ISlangBlob> spirv;
			pointsSlangModule->getTargetCode(0, spirv.writeRef());

			VkShaderModuleCreateInfo shaderModuleInfo{ .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spirv->getBufferSize(), .pCode = (uint32_t*)spirv->getBufferPointer() };
			check(vkCreateShaderModule(device, &shaderModuleInfo, nullptr, &pointsShaderModule), "Unable to create points shader module");

			// Compile lines shader
			linesSlangModule->getTargetCode(0, spirv.writeRef());

			shaderModuleInfo = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = spirv->getBufferSize(), .pCode = (uint32_t*)spirv->getBufferPointer() };
			check(vkCreateShaderModule(device, &shaderModuleInfo, nullptr, &linesShaderModule), "Unable to create lines shader module");
		}

		void createPipeline()
		{
			// Set pipeline layout to include push constant for shader data
			VkPushConstantRange pushConstantRange{ .stageFlags = VK_SHADER_STAGE_VERTEX_BIT, .size = sizeof(VkDeviceAddress) };
			VkPipelineLayoutCreateInfo pipelineLayoutInfo{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
				.setLayoutCount = 1,
				.pSetLayouts = &descriptorSetLayout,
				.pushConstantRangeCount = 1,
				.pPushConstantRanges = &pushConstantRange
			};
			check(vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout), "Unable to create pipeline layout");

			// Define shader stages and vertex data properties
			std::vector<VkPipelineShaderStageCreateInfo> pointsShaderStages
			{
				{ .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = pointsShaderModule, .pName = "main" },
				{ .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = pointsShaderModule, .pName = "main" }
			};
			std::vector<VkPipelineShaderStageCreateInfo> linesShaderStages
			{
				{ .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = linesShaderModule, .pName = "main" },
				{ .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = linesShaderModule, .pName = "main" }
			};
			VkVertexInputBindingDescription vertexBinding{ .binding = 0, .stride = sizeof(MarkerParticle), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX };
			std::vector<VkVertexInputAttributeDescription> vertexAttributes // TODO: Keep as vector in case I add more attributes later
			{
				{ .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT }
			};
			VkPipelineVertexInputStateCreateInfo vertexInputState
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
				.vertexBindingDescriptionCount = 1,
				.pVertexBindingDescriptions = &vertexBinding,
				.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributes.size()),
				.pVertexAttributeDescriptions = vertexAttributes.data(),
			};

			// Set primitive type
			VkPipelineInputAssemblyStateCreateInfo pointsInputAssemblyState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, 
				.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST
			};

			VkPipelineInputAssemblyStateCreateInfo linesInputAssemblyState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
				.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST
			};

			// Set dynamic states for viewport and scissor
			std::vector<VkDynamicState> dynamicStates{ VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
			VkPipelineDynamicStateCreateInfo dynamicState
			{ 
				.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, 
				.dynamicStateCount = 2, 
				.pDynamicStates = dynamicStates.data()
			};

			// Various other necessary settings
			VkPipelineViewportStateCreateInfo viewportState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, 
				.viewportCount = 1, 
				.scissorCount = 1
			};
			VkPipelineRasterizationStateCreateInfo rasterizationState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
				.lineWidth = 1.0f
			};
			VkPipelineMultisampleStateCreateInfo multisampleState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
				.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
			};
			VkPipelineDepthStencilStateCreateInfo depthStencilState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
				.depthTestEnable = VK_TRUE,
				.depthWriteEnable = VK_TRUE,
				.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL
			};
			VkPipelineColorBlendAttachmentState blendAttachment{ .colorWriteMask = 0xF };
			VkPipelineColorBlendStateCreateInfo colorBlendState{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
				.attachmentCount = 1,
				.pAttachments = &blendAttachment
			};

			VkPipelineRenderingCreateInfo renderingInfo{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
				.colorAttachmentCount = 1,
				.pColorAttachmentFormats = &imageFormat,
				.depthAttachmentFormat = depthFormat
			};

			VkGraphicsPipelineCreateInfo pointsPipelineInfo{
				.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
				.pNext = &renderingInfo,
				.stageCount = 2,
				.pStages = pointsShaderStages.data(),
				.pVertexInputState = &vertexInputState,
				.pInputAssemblyState = &pointsInputAssemblyState,
				.pViewportState = &viewportState,
				.pRasterizationState = &rasterizationState,
				.pMultisampleState = &multisampleState,
				.pDepthStencilState = &depthStencilState,
				.pColorBlendState = &colorBlendState,
				.pDynamicState = &dynamicState,
				.layout = pipelineLayout
			};

			VkGraphicsPipelineCreateInfo linesPipelineInfo{
				.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
				.pNext = &renderingInfo,
				.stageCount = 2,
				.pStages = linesShaderStages.data(),
				.pVertexInputState = &vertexInputState,
				.pInputAssemblyState = &linesInputAssemblyState,
				.pViewportState = &viewportState,
				.pRasterizationState = &rasterizationState,
				.pMultisampleState = &multisampleState,
				.pDepthStencilState = &depthStencilState,
				.pColorBlendState = &colorBlendState,
				.pDynamicState = &dynamicState,
				.layout = pipelineLayout
			};

			std::vector<VkGraphicsPipelineCreateInfo> pipelineInfos
			{
				pointsPipelineInfo, linesPipelineInfo
			};

			std::array<VkPipeline, 2> pipelines;

			check(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 2, pipelineInfos.data(), nullptr, pipelines.data()), "Unable to create graphics pipelines");

			pointsPipeline = pipelines[0];
			linesPipeline = pipelines[1];
		}

		void initSimulator()
		{
			simulator = new Simulator(
				1.0,
				0.1,
				0.001,
				1.0,
				-5,
				5,
				-5,
				5,
				-5,
				5,
				9.81,
				0.0,
				1.0,
				1.0
			);
		}

		void init()
		{
			initInstance();
			initDevice();
			loadExtensions();
			initVMA();
			initWindow();
			initSwapchain();
			initSimulator();
			initDescriptorSetLayout();
			allocateBuffers();
			initSyncObjects();
			initCommandPool();
			initShader();
			createPipeline();
		}

		void runUpdateLoop()
		{
			uint64_t lastTime{ SDL_GetTicks() };
			bool quit{ false };

			while (!quit)
			{
				// Wait for image acquisition
				check(vkWaitForFences(device, 1, &fences[frameIndex], true, UINT64_MAX), "Unable to wait for image acquisition fence");
				check(vkResetFences(device, 1, &fences[frameIndex]), "Unable to reset image acquisition fence");
				checkSwapchain(vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, imageAcquiredSemaphores[frameIndex], VK_NULL_HANDLE, &imageIndex), "Unable to acquire next swapchain image");

				// Update shader data
				shaderData.projection = glm::perspective(glm::radians(45.0f), (float) windowSize.x / (float) windowSize.y, 0.1f, 32.0f);
				shaderData.view = glm::translate(glm::mat4(1.0f), cameraPosition);
				shaderData.rotation = glm::mat4_cast(glm::quat(cameraRotation));
				memcpy(shaderDataBuffers[frameIndex].allocationInfo.pMappedData, &shaderData, sizeof(ShaderData));

				std::vector<glm::ivec3> cellPositions;
				std::vector<uint32_t> cellTypes;
				uint32_t cellCount = 0;

				for (auto& cell : simulator->grid)
				{
					cellCount++;
					cellPositions.push_back(cell.second->pos);
					cellTypes.push_back(cell.second->cellType);
				}
				
				if (cellCount)
				{
					memcpy(cellPositionBufferAllocationProperties[frameIndex].pMappedData, cellPositions.data(), cellPositions.size() * sizeof(glm::ivec3));
					memcpy(cellTypeBufferAllocationProperties[frameIndex].pMappedData, cellTypes.data(), cellTypes.size() * sizeof(uint32_t));
				}

				// Build command buffer
				auto commandBuffer = commandBuffers[frameIndex];
				check(vkResetCommandBuffer(commandBuffer, 0), "Unable to reset command buffer");

				VkCommandBufferBeginInfo commandBufferBeginInfo{ .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
				check(vkBeginCommandBuffer(commandBuffer, &commandBufferBeginInfo), "Unable to start command buffer recording");

				// Set barriers for color and depth images to change image layout to optimal
				std::array<VkImageMemoryBarrier2, 2> outputBarriers
				{
					VkImageMemoryBarrier2
					{
						.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
						.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
						.srcAccessMask = 0,
						.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
						.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
						.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
						.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
						.image = swapchainImages[imageIndex],
						.subresourceRange{ .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
					},
					VkImageMemoryBarrier2
					{
						.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
						.srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
						.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
						.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
						.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
						.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
						.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
						.image = depthImage,
						.subresourceRange{ .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, .levelCount = 1, .layerCount = 1 }
					}
				};
				VkDependencyInfo barrierDependencyInfo
				{
					.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
					.imageMemoryBarrierCount = 2,
					.pImageMemoryBarriers = outputBarriers.data()
				};
				vkCmdPipelineBarrier2(commandBuffer, &barrierDependencyInfo);

				// Update vertex buffer
				memcpy(vTempBufferAllocationProperties[frameIndex].pMappedData, simulator->markerParticles.data(), vBufferSize);

				// TODO: Flush if coherent flag unavailable

				VkBufferCopy copyRegion{
					.srcOffset = 0,
					.dstOffset = 0,
					.size = vBufferSize
				};
				vkCmdCopyBuffer(commandBuffer, vTempBuffers[frameIndex], vBuffers[frameIndex], 1, &copyRegion);

				// Barrier for temp to vBuffer transfer
				VkBufferMemoryBarrier2 barrierCopy
				{
					.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
					.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
					.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
					.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
					.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT,
					.buffer = vBuffers[frameIndex],
					.offset = 0,
					.size = VK_WHOLE_SIZE
				};
				VkDependencyInfo barrierCopyDependencyInfo{
					.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
					.bufferMemoryBarrierCount = 1,
					.pBufferMemoryBarriers = &barrierCopy
				};
				vkCmdPipelineBarrier2(commandBuffer, &barrierCopyDependencyInfo);

				// Start rendering
				VkRenderingAttachmentInfo colorAttachmentInfo
				{
					.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
					.imageView = swapchainImageViews[imageIndex],
					.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
					.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
					.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
					.clearValue{ .color{ 0.0f, 0.0f, 0.0f, 1.0f } }
				};
				VkRenderingAttachmentInfo depthAttachmentInfo
				{
					.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
					.imageView = depthImageView,
					.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
					.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
					.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
					.clearValue = { .depthStencil = { 1.0f,  0 } }
				};
				VkRenderingInfo renderingInfo
				{
					.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
					.renderArea{ .extent{ .width = static_cast<uint32_t>(windowSize.x), .height = static_cast<uint32_t>(windowSize.y) } },
					.layerCount = 1,
					.colorAttachmentCount = 1,
					.pColorAttachments = &colorAttachmentInfo,
					.pDepthAttachment = &depthAttachmentInfo
				};
				vkCmdBeginRendering(commandBuffer, &renderingInfo);

				// Update viewport and scissor
				VkViewport viewport
				{
					.width = static_cast<float>(windowSize.x),
					.height = static_cast<float>(windowSize.y),
					.minDepth = 0.0f,
					.maxDepth = 1.0f
				};
				vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

				VkRect2D scissor{ .extent{ .width = static_cast<uint32_t>(windowSize.x), .height = static_cast<uint32_t>(windowSize.y) } };
				vkCmdSetScissor(commandBuffer, 0, 1, &scissor); // TODO: Check if swapped order broke anything; I don't think it should though.

				// Draw particles
				vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pointsPipeline);

				VkDeviceSize vOffset{ 0 };

				vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vBuffers[frameIndex], &vOffset);
				vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(VkDeviceAddress), &shaderDataBuffers[frameIndex].deviceAddress);

				vkCmdDraw(commandBuffer, vertexCount, 1, 0, 0);

				// Bind pipeline and buffers
				vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, linesPipeline);

				vkCmdBindVertexBuffers(commandBuffer, 0, 1, &boundsBuffer, &vOffset);
				vkCmdBindIndexBuffer(commandBuffer, boundsBuffer, boundsVertexBufferSize, VK_INDEX_TYPE_UINT16);

				// Write to push descriptors
				std::array<VkWriteDescriptorSet, 2> writeDescriptorSets{};

				writeDescriptorSets[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				writeDescriptorSets[0].dstSet = 0;
				writeDescriptorSets[0].dstBinding = 0;
				writeDescriptorSets[0].descriptorCount = 1;
				writeDescriptorSets[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
				writeDescriptorSets[0].pBufferInfo = &cellPositionDescriptorBufferInfo[frameIndex];

				writeDescriptorSets[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				writeDescriptorSets[1].dstSet = 0;
				writeDescriptorSets[1].dstBinding = 1;
				writeDescriptorSets[1].descriptorCount = 1;
				writeDescriptorSets[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
				writeDescriptorSets[1].pBufferInfo = &cellTypeDescriptorBufferInfo[frameIndex];

				vkCmdPushDescriptorSetKHR(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 2, writeDescriptorSets.data());

				// Draw
				if (!showCells)
				{
					vkCmdDrawIndexed(commandBuffer, 24, 1, 0, 0, 0);
				}
				else {
					vkCmdDrawIndexed(commandBuffer, 24, 1 + cellCount, 0, 0, 0);
				}

				vkCmdEndRendering(commandBuffer);

				// Set barrier to change color image layout to presentation layout
				VkImageMemoryBarrier2 barrierPresent
				{
					.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
					.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
					.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
					.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
					.dstAccessMask = 0,
					.oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
					.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
					.image = swapchainImages[imageIndex],
					.subresourceRange{ .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
				};
				VkDependencyInfo barrierPresentDependencyInfo{
					.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
					.imageMemoryBarrierCount = 1,
					.pImageMemoryBarriers = &barrierPresent
				};
				vkCmdPipelineBarrier2(commandBuffer, &barrierPresentDependencyInfo);

				check(vkEndCommandBuffer(commandBuffer), "Unable to end command buffer recording");

				// Submit to graphics queue
				VkSemaphoreSubmitInfo waitSemaphoreInfo
				{
					.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
					.semaphore = imageAcquiredSemaphores[frameIndex],
					.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
				};
				VkCommandBufferSubmitInfo commandBufferSubmitInfo
				{
					.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
					.commandBuffer = commandBuffer
				};
				VkSemaphoreSubmitInfo signalSemaphoreInfo{
					.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
					.semaphore = renderCompleteSemaphores[imageIndex],
					.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
				};
				VkSubmitInfo2 submitInfo
				{
					.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
					.waitSemaphoreInfoCount = 1,
					.pWaitSemaphoreInfos = &waitSemaphoreInfo,
					.commandBufferInfoCount = 1,
					.pCommandBufferInfos = &commandBufferSubmitInfo,
					.signalSemaphoreInfoCount = 1,
					.pSignalSemaphoreInfos = &signalSemaphoreInfo,
				};

				check(vkQueueSubmit2(queue, 1, &submitInfo, fences[frameIndex]), "Unable to submit render commands to graphics queue");

				// Present image
				frameIndex = (frameIndex + 1) % maxFramesInFlight;

				VkPresentInfoKHR presentInfo
				{
					.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
					.waitSemaphoreCount = 1,
					.pWaitSemaphores = &renderCompleteSemaphores[imageIndex],
					.swapchainCount = 1,
					.pSwapchains = &swapchain,
					.pImageIndices = &imageIndex
				};

				checkSwapchain(vkQueuePresentKHR(queue, &presentInfo), "Unable to present image from graphics queue");

				// Event polling
				float elapsedTime{ (SDL_GetTicks() - lastTime) / 1000.0f };
				lastTime = SDL_GetTicks();

				for (SDL_Event event; SDL_PollEvent(&event);)
				{
					if (event.type == SDL_EVENT_QUIT)
					{
						quit = true;
						break;
					}
					// TODO: Add relative quaternian rotation to camera rotation
					if (event.type == SDL_EVENT_MOUSE_MOTION) {
						if (event.button.button == SDL_BUTTON_LEFT) {
							cameraRotation.y += (float)event.motion.xrel * elapsedTime;
						}
					}
					if (event.type == SDL_EVENT_MOUSE_WHEEL) {
						cameraPosition.z += (float)event.wheel.y * elapsedTime * 100.0f;
					}
					if (event.type == SDL_EVENT_KEY_DOWN) {
						if (event.key.key == SDLK_P) {
							simulatorPaused = !simulatorPaused;
						}
						if (event.key.key == SDLK_S) {
							showCells = !showCells;
						}
					}
					// Window resize
					if (event.type == SDL_EVENT_WINDOW_RESIZED)
					{
						updateSwapchain = true;
					}
				}

				// TODO: Update simulator (temp code since technically Vulkan always displays the LAST simulation update)
				if (!simulatorPaused)
				{
					simulator->update(elapsedTime);
				}

				// Recreate swapchain on window resize
				if (updateSwapchain)
				{
					// Update swapchain info
					check(SDL_GetWindowSize(window, &windowSize.x, &windowSize.y), "Unable to fetch SDL window size");
					updateSwapchain = false;
					check(vkDeviceWaitIdle(device), "Unable to wait for device operations to finish");
					check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex], surface, &surfaceCapabilities), "Unable to get physical device surface capabilities");

					swapchainInfo.oldSwapchain = swapchain;
					swapchainInfo.imageExtent = { .width = static_cast<uint32_t>(windowSize.x), .height = static_cast<uint32_t>(windowSize.y) };
					check(vkCreateSwapchainKHR(device, &swapchainInfo, nullptr, &swapchain), "Unable to recreate swapchain");

					// Recreate swapchain images
					for (auto i = 0; i < imageCount; i++) {
						vkDestroyImageView(device, swapchainImageViews[i], nullptr);
					}

					check(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr), "Unable to fetch swapchain image count");
					swapchainImages.resize(imageCount);
					check(vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapchainImages.data()), "Unable to fetch swapchain images");

					// Recreate swapchain image views
					swapchainImageViews.resize(imageCount);

					for (auto i = 0; i < imageCount; i++) {
						VkImageViewCreateInfo viewInfo
						{
							.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
							.image = swapchainImages[i],
							.viewType = VK_IMAGE_VIEW_TYPE_2D,
							.format = imageFormat,
							.subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
						};

						check(vkCreateImageView(device, &viewInfo, nullptr, &swapchainImageViews[i]), "Unable to recreate image view for color image");
					}

					// Recreate semaphores
					for (auto& semaphore : renderCompleteSemaphores) {
						vkDestroySemaphore(device, semaphore, nullptr);
					}

					renderCompleteSemaphores.resize(imageCount);

					for (auto& semaphore : renderCompleteSemaphores) {
						check(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &semaphore), "Unable to recreate render complete semaphore");
					}

					vkDestroySwapchainKHR(device, swapchainInfo.oldSwapchain, nullptr);

					// Recreate depth image and depth image view
					vmaDestroyImage(allocator, depthImage, depthImageAllocation);
					vkDestroyImageView(device, depthImageView, nullptr);
					depthImageInfo.extent = { .width = static_cast<uint32_t>(windowSize.x), .height = static_cast<uint32_t>(windowSize.y), .depth = 1 };

					VmaAllocationCreateInfo allocationInfo{ .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, .usage = VMA_MEMORY_USAGE_AUTO };
					check(vmaCreateImage(allocator, &depthImageInfo, &allocationInfo, &depthImage, &depthImageAllocation, nullptr), "Unable to recreate depth image");

					VkImageViewCreateInfo viewInfo{ .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = depthImage, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = depthFormat, .subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, .levelCount = 1, .layerCount = 1 } };
					check(vkCreateImageView(device, &viewInfo, nullptr, &depthImageView), "Unable to recreate depth image view");
				}
			}
		}

		Application()
		{
			init();
			runUpdateLoop();

		}
		~Application()
		{
			// Destroy simulator
			delete simulator;

			// Destroy Vulkan objects
			check(vkDeviceWaitIdle(device), "Unable to wait for device to finish operations");
			for (auto i = 0; i < maxFramesInFlight; i++) {
				vkDestroyFence(device, fences[i], nullptr);
				vkDestroySemaphore(device, imageAcquiredSemaphores[i], nullptr);
				vmaDestroyBuffer(allocator, shaderDataBuffers[i].buffer, shaderDataBuffers[i].allocation);
				vmaDestroyBuffer(allocator, vBuffers[i], vBufferAllocations[i]);
				vmaDestroyBuffer(allocator, vTempBuffers[i], vTempBufferAllocations[i]);
				vmaDestroyBuffer(allocator, cellPositionBuffers[i], cellPositionBufferAllocations[i]);
				vmaDestroyBuffer(allocator, cellTypeBuffers[i], cellTypeBufferAllocations[i]);
			}
			for (auto i = 0; i < renderCompleteSemaphores.size(); i++) {
				vkDestroySemaphore(device, renderCompleteSemaphores[i], nullptr);
			}
			vmaDestroyImage(allocator, depthImage, depthImageAllocation);
			vkDestroyImageView(device, depthImageView, nullptr);
			for (auto i = 0; i < swapchainImageViews.size(); i++) {
				vkDestroyImageView(device, swapchainImageViews[i], nullptr);
			}
			vmaDestroyBuffer(allocator, boundsBuffer, boundsBufferAllocation);
			vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
			vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
			vkDestroyPipeline(device, pointsPipeline, nullptr);
			vkDestroyPipeline(device, linesPipeline, nullptr);
			vkDestroySwapchainKHR(device, swapchain, nullptr);
			vkDestroySurfaceKHR(instance, surface, nullptr);
			vkDestroyCommandPool(device, commandPool, nullptr);
			vkDestroyShaderModule(device, pointsShaderModule, nullptr);
			vkDestroyShaderModule(device, linesShaderModule, nullptr);
			vmaDestroyAllocator(allocator);
			SDL_DestroyWindow(window);
			SDL_QuitSubSystem(SDL_INIT_VIDEO);
			SDL_Quit();
			vkDestroyDevice(device, nullptr);
			vkDestroyInstance(instance, nullptr);
		}
};

int main(int argc, char* argv[])
{
	Application application{};
}