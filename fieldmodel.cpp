#include <QFile>
#include <QPointF>
#include <QTextStream>
#include <QDebug>
#include "fieldmodel.h" 

GrdSurface::GrdSurface(const QString & fileName){
    if(!fileName.isEmpty()){
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream grdInput(&file);
            QString line = grdInput.readLine();
            if(line.startsWith("DSAA")){
                grdInput >> m_nx>>m_ny;grdInput.readLine();
                if (m_nx>0&&m_ny>0){
                    double x1,x2,y1,y2;
                    grdInput >> x1 >> x2; grdInput.readLine();
                    grdInput >> y1 >> y2; grdInput.readLine();
                    grdInput.readLine();
                    m_origin=QPointF(0,0); 
                    m_space=QPointF((x2-x1)/m_nx, (y2-y1)/m_ny);
                    m_values.reserve(m_nx*m_ny);
                    bool flag=true;
                    while (!grdInput.atEnd()){  
                        float val=0;
                        line=grdInput.readLine();
                        QTextStream grdLine(&line);
                        while (!grdLine.atEnd()) {
                            grdLine>>val;
                            if(val==9.8e+5)  val=0; 
                            m_values.push_back(val);
                            if (flag){m_minValue=m_maxValue=val;flag=false;}
                            else{if(val<m_minValue)m_minValue=val;if(val>m_maxValue)m_maxValue=val;}
                        }
                    }
                }
            }
        }               
    }
    if (!(m_values.size()==m_nx*m_ny)) qDebug()<<"Values "<<m_values.size()<<"nx*ny= "<<m_nx*m_ny;
}
void GrdSurface::buildPlane(float level){
    int index=0;
    for(int i=0;i<m_ny;i++)
        for(int j=0;j<m_nx;j++) {m_values[index++]=level;}
}
 FieldModel::FieldModel(){

 }
FieldModel::~FieldModel(){
    delete m_topSurface;
    delete m_bottomSurface;
    delete m_parameterSurface;
 }

 int FieldModel::loadSurfaces(){
    m_topSurface=new GrdSurface("top.grd");
 //   m_topSurface->buildPlane(0.1f);
    m_bottomSurface=new GrdSurface("bottom.grd");
//    m_bottomSurface->buildPlane(-0.1f);
    m_parameterSurface=new GrdSurface("parameter.grd");
//    m_parameterSurface->buildPlane(0.11);
    return 0;
}
QPointF FieldModel::getCenter(){
    if(m_topSurface==nullptr){return QPointF(0,0);};
    QPointF size=getSize();
    return QPointF(m_topSurface->origin().x()+size.x()/2,m_topSurface->origin().y()+size.y()/2);
}

QPointF FieldModel::getSize(){
    if(m_topSurface==nullptr){return QPointF(0,0);};
    return QPointF(m_topSurface->space().x()*m_topSurface->nx(),m_topSurface->space().y()*m_topSurface->ny());

}
