#pragma once
#include <QVulkanWindow>
#include <QVulkanFunctions>
#include <QMouseEvent>
#include <QWheelEvent>
#include "fieldmodel.h"

class vkWindow; 
class vkPainter : public QVulkanWindowRenderer
{
public:
    explicit vkPainter(vkWindow *window,FieldModel& fieldModel);

    void initResources() override;
    void initSwapChainResources() override;
    void releaseSwapChainResources() override;
    void releaseResources() override;
    void startNextFrame() override;

private:
    vkWindow *m_window;
    QVulkanDeviceFunctions *m_devFuncs = nullptr;

    VkBuffer m_vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer m_uniformBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_uniformBufferMemory = VK_NULL_HANDLE;
    VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;
    VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_pipeline = VK_NULL_HANDLE;

    QMatrix4x4 m_projection;
    QMatrix4x4 m_view;
    QMatrix4x4 m_model;

    VkShaderModule createShaderModule(const QString &path);
    void createBuffer(const void *data, VkDeviceSize size, VkBufferUsageFlags usage,VkBuffer &buffer, VkDeviceMemory &memory);
    void createVertexBuffer();
    void createUniformBuffer();
    void createDescriptorSetLayout();
    void createDescriptorPool();
    void createDescriptorSet();
    void createPipeline();
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

    VkBuffer m_indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_indexBufferMemory = VK_NULL_HANDLE;
    uint32_t m_indexCount = 0;
    void createMeshBuffers();
    QVector3D modelToScene(const QVector3D& modelCoord);


    FieldModel& m_fieldModel;

};