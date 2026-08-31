#pragma once
#include <QVulkanWindow>
#include "fieldmodel.h"

class vkWindow : public QVulkanWindow
{
public:
    QVulkanWindowRenderer *createRenderer() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    float camHorizAngle=0.0;
    float camVertAngle=0.0;
    float camDistance=5.0;

private:
    std::unique_ptr<FieldModel> m_fieldModel;
    QPoint m_lastMousePos;
};