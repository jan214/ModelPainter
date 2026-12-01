#include <QMainWindow>
#include <QApplication>
#include <QDockWidget>
#include <QVBoxLayout>
#include <QToolButton>
#include <QScreen>
#include <QDebug>
#include <QObject>
#include <QSlider>
#include <QMenuBar>
#include <QFileDialog>
#include <QTextStream>
#include <QBuffer>
#include <QToolBar>

#include "openglwidget.h"
#include "dockwidget.h"
#include "graphicsview.h"
#include "shader.h"
#include "brushwidget.h"
#include "contactdialog.h"
#include "modelloader.h"
#include "enumtypes.h"

int main(int argc, char **argv)
{
    setbuf(stdout, NULL);

#ifndef __EMSCRIPTEN__
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts, true);
    QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL, true);
#endif

    QSurfaceFormat defaultFormat;
    defaultFormat.setVersion(3,0);
    defaultFormat.setSamples(4);
    defaultFormat.setProfile(QSurfaceFormat::CompatibilityProfile);
#if defined(__EMSCRIPTEN__)
    defaultFormat.setRenderableType(QSurfaceFormat::OpenGLES);
#else
    defaultFormat.setRenderableType(QSurfaceFormat::OpenGL);
#endif
    defaultFormat.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    defaultFormat.setOption(QSurfaceFormat::DeprecatedFunctions);
    defaultFormat.setDepthBufferSize(24);
    defaultFormat.setStencilBufferSize(8);
    defaultFormat.setColorSpace(QSurfaceFormat::sRGBColorSpace);

    QSurfaceFormat::setDefaultFormat(defaultFormat);

    const std::unique_ptr<QApplication> application = std::make_unique<QApplication>(argc, argv);

    const QScreen* const screen = QGuiApplication::primaryScreen();

    const std::unique_ptr<QMainWindow> window = std::make_unique<QMainWindow>();
    const float relationWindowSize = 0.7f;
    window->resize(screen->size().width() * relationWindowSize, screen->size().height() * relationWindowSize);

    QFile qssFile(":/styles/style.qss");
    if (qssFile.open(QFile::ReadOnly | QFile::Text)) {
        printf("qssFile open\n");
        QString qssFileText = QString::fromUtf8(qssFile.readAll());
        application->setStyleSheet(qssFileText);
        qssFile.close();
    }

    // this line needs to be moved once this architecture is better
    GLuint baseColorTexture;
    GLuint baseNormalTexture;
    GLuint baseHeightTexture;
    RenderMode renderMode = RenderMode::PBR;

    OpenGLWidget* const openGLWidget = new OpenGLWidget(renderMode, baseColorTexture, baseNormalTexture, baseHeightTexture, window.get());

    DockWidget brushDockWidget(window.get());

    brushDockWidget.setWindowTitle("Brush Configuration");
    const std::unique_ptr<BrushWidget> brushWidget = std::make_unique<BrushWidget>(&brushDockWidget);

    QObject::connect(brushWidget.get(), &BrushWidget::BrushChanged, openGLWidget, &OpenGLWidget::OnBrushChanged, Qt::QueuedConnection);
    brushWidget->InitializeBrushImage();

    brushDockWidget.setWidget(brushWidget.get());
    window->addDockWidget(Qt::RightDockWidgetArea, &brushDockWidget);

    DockWidget graphicsViewDockWidget(window.get());
    graphicsViewDockWidget.setWindowTitle("Graphics View");
    QWidget graphicsViewWrapperWidget(&graphicsViewDockWidget);
    QVBoxLayout graphicsViewWrapperLayout(&graphicsViewWrapperWidget);
    const std::unique_ptr<GraphicsView> graphicsView = std::make_unique<GraphicsView>(renderMode, baseColorTexture, baseNormalTexture, baseHeightTexture, &graphicsViewWrapperWidget);
    graphicsViewWrapperLayout.addWidget(graphicsView.get());

    QObject::connect(openGLWidget, &OpenGLWidget::DrawChanged, graphicsView->viewport(), qOverload<>(&QWidget::update));
    QObject::connect(graphicsView.get(), &GraphicsView::drawChanged, openGLWidget, &OpenGLWidget::OnDrawChanged, Qt::QueuedConnection);

    graphicsViewDockWidget.setWidget(&graphicsViewWrapperWidget);
    window->addDockWidget(Qt::RightDockWidgetArea, &graphicsViewDockWidget);

    QAction* renderModeShortcut = new QAction(window.get());
    renderModeShortcut->setShortcut(QKeySequence(Qt::Key_M));
    renderModeShortcut->setShortcutContext(Qt::ApplicationShortcut);
    QObject::connect(renderModeShortcut, &QAction::triggered, [&renderMode, &openGLWidget, &graphicsView, &brushWidget]() {
        renderMode++;

        if (renderMode == RenderMode::PBR) {
            brushWidget->SetColorPalette(RenderMode::PBR);
        } else if (renderMode == RenderMode::Albedo) {
            brushWidget->SetColorPalette(RenderMode::Albedo);
        } else if (renderMode == RenderMode::Normal) {
            brushWidget->SetNormaPalette(RenderMode::Normal);
            openGLWidget->OnBrushChanged(brushWidget->GetBrushImage());
        }
        openGLWidget->update();
        graphicsView->viewport()->update();
    });
    window->addAction(renderModeShortcut);

    // main window menu bar actions should be moved into custom QMainWindow class when created
    QMenu* const fileMenu = window->menuBar()->addMenu("File");
    QAction* const loadModelAction = fileMenu->addAction("Load Model...");
    QObject::connect(loadModelAction, &QAction::triggered, [&window]() {
        auto fileContentReady = [](const QString& fileName, const QByteArray& fileContent) {
            if (!fileName.isEmpty()) {
                QString objText = QString::fromUtf8(fileContent);
                QTextStream objTextStream(&objText);
                ModelLoader::GetInstance().LoadModel(objTextStream);
            }
            };

        QFileDialog::getOpenFileContent("Model Files(*.obj *.fbx);; All Files(*)", fileContentReady, window.get());
    });

    QAction* const exportTextureAction = fileMenu->addAction("Export Texture...");
    QObject::connect(exportTextureAction, &QAction::triggered, [&graphicsView]() {
        QByteArray textureByteArray = graphicsView->GetBaseColorTexture();
        QByteArray newByteArray;
        QImage saveImage(reinterpret_cast<const uchar*>(textureByteArray.constData()), 512, 512, QImage::Format_RGBA8888);
        QBuffer buffer(&newByteArray);
        buffer.open(QIODevice::WriteOnly);
        if (!saveImage.save(&buffer, "PNG")) {
            printf("image could not be saved in format\n");
        }

        QFileDialog::saveFileContent(newByteArray, "texture");
    });

    QMenu* const windowsMenu = window->menuBar()->addMenu("Windows");
    QAction* const brushDockWidgetVisibleAction = windowsMenu->addAction("Brush Widget");
    brushDockWidgetVisibleAction->setCheckable(true);
    brushDockWidgetVisibleAction->setChecked(true);
    QObject::connect(brushDockWidgetVisibleAction, &QAction::toggled, [&brushDockWidget](const bool checked) { brushDockWidget.setVisible(!brushDockWidget.isVisible()); });

    QAction* const graphicsViewDockWidgetVisibleAction = windowsMenu->addAction("Graphics View");
    graphicsViewDockWidgetVisibleAction->setCheckable(true);
    graphicsViewDockWidgetVisibleAction->setChecked(true);
    QObject::connect(graphicsViewDockWidgetVisibleAction, &QAction::toggled, [&graphicsViewDockWidget](const bool checked) { graphicsViewDockWidget.setVisible(!graphicsViewDockWidget.isVisible()); });

    QMenu* const viewMenu = window->menuBar()->addMenu("View");
    QAction* const viewPBRAction = viewMenu->addAction("PBR");
    QObject::connect(viewPBRAction, &QAction::triggered, [&renderMode,&openGLWidget,&graphicsView](){ renderMode = RenderMode::PBR; openGLWidget->update(); graphicsView->viewport()->update();});
    QAction* const viewAlbedoAction = viewMenu->addAction("Albedo");
    QObject::connect(viewAlbedoAction, &QAction::triggered, [&renderMode,&openGLWidget,&graphicsView](){ renderMode = RenderMode::Albedo; openGLWidget->update(); graphicsView->viewport()->update();});
    QAction* const viewNormalAction = viewMenu->addAction("Normal");
    QObject::connect(viewNormalAction, &QAction::triggered, [&renderMode,&openGLWidget,&graphicsView](){ renderMode = RenderMode::Normal; openGLWidget->update(); graphicsView->viewport()->update();});
    QAction* const viewHeightAction = viewMenu->addAction("Height");
    QObject::connect(viewHeightAction, &QAction::triggered, [&renderMode,&openGLWidget,&graphicsView](){ renderMode = RenderMode::Height; openGLWidget->update(); graphicsView->viewport()->update();});

    QMenu* const helpMenu = window->menuBar()->addMenu("Help");
    QAction* const contactAction = helpMenu->addAction("Contact");
    QObject::connect(contactAction, &QAction::triggered, []() { ContactDialog::GetInstance().show(); });

    window->setCentralWidget(openGLWidget);
    window->show();

    return application->exec();
}
