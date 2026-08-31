#include "vkwindow.h"
#include "vkPainter.h"
#include "fieldmodel.h"

QVulkanWindowRenderer *vkWindow::createRenderer()
{
    m_fieldModel = std::make_unique<FieldModel>();
    m_fieldModel->loadSurfaces();
    return new vkPainter(this,*m_fieldModel);
}
void vkWindow::mousePressEvent(QMouseEvent *event)
{
    m_lastMousePos = event->pos();
}

void vkWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        QPoint len = event->pos() - m_lastMousePos;
        camHorizAngle+=len.x()*0.5f;
        camVertAngle+=len.y()*0.5f;
        camVertAngle = qBound(-89.0f, camVertAngle, 89.0f);
        requestUpdate();
    }
    m_lastMousePos = event->pos();
}

void vkWindow::wheelEvent(QWheelEvent *event)
{
    camDistance -= event->angleDelta().y() * 0.005f;
    camDistance = qBound(2.0f, camDistance, 20.0f);
    requestUpdate();
}