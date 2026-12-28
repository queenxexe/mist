#pragma once
#include <vulkan/vulkan.h>
#include <glslang/Public/ShaderLang.h>
#include <spirv_cross/spirv_cross.hpp>
#include "renderer/Shader.hpp"

namespace mist {
	struct PreprocessInfo {
		uint32_t subpassIndex;
		bool depthTestingEnabled;
		CullMode cullMode;
		std::unordered_map<EShLanguage, std::string> shaderSources;
	};

	struct InputShaderResource {
		uint32_t binding;
		uint32_t location;
		uint32_t offset;
		uint32_t stride;
		VkFormat format;
		VkVertexInputRate inputRate;
		VkShaderStageFlags flags;
	};

	struct PushConstantResource {
		uint32_t offset;
		uint32_t size;
		VkShaderStageFlags flags;
	};

	struct ShaderDescriptorResource {
		VkDescriptorType type;
		uint32_t binding;
        uint32_t offset;
        uint32_t size;
		uint32_t count;
		uint32_t set;
		VkShaderStageFlags flags;
	};

	struct InputAttachmentResource {
		ShaderDescriptorResource resource;
		uint32_t imageIndex;
	};

	struct VulkanShaderStage {
		EShLanguage language;
		VkShaderStageFlagBits stage;
		VkShaderModule module;
	};

	class VulkanShader : public Shader {
	public:
		VulkanShader(const std::string& path);
		virtual ~VulkanShader();

		VulkanShader(const VulkanShader& other) = delete;
		VulkanShader& operator=(const VulkanShader& other) = delete;

		virtual void Cleanup() override;

		virtual void Bind(const uint8_t renderDataId) const override;
		virtual void Unbind(const uint8_t renderDataId) const override;

		virtual void SetPushConstant(const uint8_t renderDataId, const std::string& name, const int size, const void* value) override;

		virtual const std::string& GetName() const override { return shaderName; }
		virtual const CullMode GetCullMode() const override { return cullMode; }
		virtual const uint32_t GetSubpassIndex() const override { return subpassIndex; }
		virtual const bool IsDepthTesting() const override { return depthTestingEnabled; }

		VkShaderModule CreateShaderModule(const std::vector<uint32_t>& spirv);
		
		inline const std::vector<VulkanShaderStage>& GetShaderStages() const { return stages; }
		inline const std::unordered_map<std::string, InputShaderResource>& GetInputResources() const { return inputs; }
		inline const std::unordered_map<std::string, ShaderDescriptorResource>& GetUboResources() const { return ubos; }
		inline const std::unordered_map<std::string, ShaderDescriptorResource>& GetStorageResources() const { return storageBuffers; }
		inline const std::unordered_map<std::string, ShaderDescriptorResource>& GetTextureResources() const { return textures; }
		inline const std::unordered_map<std::string, PushConstantResource>& GetPushConstantResources() const { return pushConstants; }
		inline const std::unordered_map<std::string, ShaderDescriptorResource>& GetShaderDescriptorResources() const { return descriptors; }
		inline const std::unordered_map<std::string, InputAttachmentResource>& GetInputAttachments() const { return inputAttachments; }
		
		const std::vector<VkDescriptorSetLayoutBinding>& GetDescriptorSetLayoutBindings(const uint32_t set) const { return descriptorSetLayoutBindings[set]; }
		const std::vector<VkDescriptorSetLayout>& GetDescriptorSetLayouts() const { return descriptorSetLayouts; }
	private:
		std::vector<uint32_t> ConvertGLSLToSPIRV(const std::string& src, EShLanguage stage);
		PreprocessInfo PreProcess(const std::string& pathRelativeTo, const std::string& src);
		uint32_t CalculateSize(const spirv_cross::Compiler& compiler, const spirv_cross::SPIRType& type);
		VkFormat GetDescriptionFormat(const spirv_cross::Compiler& compiler, const spirv_cross::SPIRType type);
		void Compile(const std::vector<uint32_t>& spirv, EShLanguage stage);
		void CreateDescriptorSetLayoutBinding(const ShaderDescriptorResource& resource);
		void CreateDescriptorSetLayouts();

		std::string shaderName;
		
		uint32_t subpassIndex;
		CullMode cullMode;
		bool depthTestingEnabled;

		std::vector<VulkanShaderStage> stages;
		std::unordered_map<std::string, PushConstantResource> pushConstants;
		std::unordered_map<std::string, InputShaderResource> inputs;
		std::unordered_map<std::string, ShaderDescriptorResource> ubos;
		std::unordered_map<std::string, ShaderDescriptorResource> storageBuffers;
		std::unordered_map<std::string, ShaderDescriptorResource> textures;
		std::unordered_map<std::string, ShaderDescriptorResource> descriptors;
		std::unordered_map<std::string, InputAttachmentResource> inputAttachments;

		std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
		std::vector<std::vector<VkDescriptorSetLayoutBinding>> descriptorSetLayoutBindings;
	};
}