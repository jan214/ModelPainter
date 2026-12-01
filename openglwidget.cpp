#include "openglwidget.h"

#include <QLayout>
#include <QEvent>
#include <QMouseEvent>
#include <QGestureEvent>
#include <QGesture>
#include <QMatrix4x4>

#include <QMimeData>
#include <QFile>
#include <QFileDialog>

#include <stack>

//#include "errorlist.h"
#include "modelloader.h"

OpenGLWidget::OpenGLWidget(RenderMode& renderMode, GLuint& baseColorTexture, GLuint& baseNormalTexture, GLuint& baseHeightTexture, QWidget* const parent) :
QOpenGLWidget(parent),
#if defined(__EMSCRIPTEN__)
QOpenGLFunctions(),
#else
QOpenGLFunctions_3_0(),
#endif
#if 0
defaultShader(),
#else
deferredObjectShader(),
deferredPostProcessingShader(),
deferredCustomFramebuffer(),
sharedRenderTextures(),
customDepthTexture(),
#endif
renderMode(renderMode),
baseColorTexture(baseColorTexture),
baseNormalTexture(baseNormalTexture),
baseHeightTexture(baseHeightTexture),
brushShader(),
brushColorTexture(),
backFramebuffer(),
mousePosition{0.0f,0.0f},
mouseDown(false),
viewWidth(0.0f),
viewHeight(0.0f),
distance(3.0f),
halfFOV(45.0f * (3.141f/180.0f)),
aspectScale(1.0f),
fovScale(cosf(halfFOV)/sinf(halfFOV)),
viewPosition{0.0f,0.0f,-distance},
viewRotation{0.0f,0.0f,0.0f},
lightPositions{-1.1f,0.0f,0.0f, 1.1f,0.0f,0.0f, 0.0f,0.0f,1.1f/*14.0f,12.0f,14.0f, -14.0f,0.0f,14.0f, -10.0f,18.0f,-14.0f*/},
transformMatrix{1.0f,0.0f,0.0f,0.0f, 0.0f,1.0f,0.0f,0.0f, 0.0f,0.0f,1.0f,0.0f ,0.0f,0.0f,0.0f,1.0f},
transformMatrix2{1.0f,0.0f,0.0f,0.0f, 0.0f,1.0f,0.0f,0.0f, 0.0f,0.0f,1.0f,0.0f ,0.0f,0.0f,0.0f,1.0f},
nearClippingPlane(0.1f),
farClippingPlane(100.0f),
//perspectiveMatrix{1.0f / (aspectScale * fovScale),0.0f,0.0f,0.0f,
//                    0.0f,1.0f / fovScale,0.0f,0.0f,
//                    0.0f,0.0f,-(farClippingPlane+nearClippingPlane)/(farClippingPlane-nearClippingPlane),-1.0f,
//                    0.0f,0.0f,-(2.0f*farClippingPlane*nearClippingPlane)/(farClippingPlane-nearClippingPlane),0.0f},
perspectiveMatrix{fovScale / aspectScale,0.0f,0.0f,0.0f,
                  0.0f,fovScale,0.0f,0.0f,
                  0.0f,0.0f,(farClippingPlane+nearClippingPlane)/(nearClippingPlane-farClippingPlane),(2.0f*farClippingPlane*nearClippingPlane)/(nearClippingPlane-farClippingPlane),
                  0.0f,0.0f,-1.0f,0.0f},
//perspectiveMatrix{fovScale / aspectScale,0.0f,0.0f,0.0f,
//                    0.0f,fovScale,0.0f,0.0f,
//                    0.0f,0.0f,(farClippingPlane+nearClippingPlane)/(nearClippingPlane-farClippingPlane),-1.0f,
//                    0.0f,0.0f,(2.0f*farClippingPlane*nearClippingPlane)/(nearClippingPlane-farClippingPlane),0.0f},
triangle{-1.0f,-1.0f,0.0f, 1.0f,-1.0f,0.0f, 1.0f,1.0f,0.0f},
triangleTextureCoordinates{0.0,0.0,1.0,0.0,1.0,1.0},
cubeVertices{1.0f,-1.0f,-1.0f,
             -1.0f, -1.0, 1.0f,
             -1.0f, -1.0, -1.0f,
             -1.0f, 1.0f, -1.0f,
             1.0f, 1.0f, 1.0f,
             1.0f, 1.0, -1.0f,
             1.0f, 1.0, -1.0f,
             1.0f, -1.0, 1.0f,
             1.0f, -1.0, -1.0f,
             1.0f, 1.0f, 1.0f,
             -1.0f, -1.0, 1.0f,
             1.0f, -1.0, 1.0f,
             -1.0f, -1.0, 1.0f,
             -1.0f, 1.0f, -1.0f,
             -1.0f, -1.0, -1.0f,
             1.0f, -1.0, -1.0f,
             -1.0f, 1.0f, -1.0f,
             1.0f, 1.0, -1.0f,
             1.0f, -1.0, -1.0f,
             1.0f, -1.0, 1.0f,
             -1.0f, -1.0, 1.0f,
             -1.0f, 1.0f, -1.0f,
             -1.0f, 1.0f, 1.0f,
             1.0f, 1.0f, 1.0f,
             1.0f, 1.0, -1.0f,
             1.0f, 1.0f, 1.0f,
             1.0f, -1.0, 1.0f,
             1.0f, 1.0f, 1.0f,
             -1.0f, 1.0f, 1.0f,
             -1.0f, -1.0, 1.0f,
             -1.0f, -1.0, 1.0f,
             -1.0f, 1.0f, 1.0f,
             -1.0f, 1.0f, -1.0f,
             1.0f, -1.0, -1.0f,
             -1.0f, -1.0, -1.0f,
             -1.0f, 1.0f, -1.0f},
cubeTextureCoordinates{0.0001f, 0.3334f,
                       0.3334f, 0.0001f,
                       0.3334f, 0.3334f,
                       0.6666f, 0.3334f,
                       0.9999f, 0.0001f,
                       0.9999f, 0.3334f,
                       0.6666f, 0.6669f,
                       0.3334f, 0.3336f,
                       0.6666f, 0.3336f,
                       0.3334f, 0.6669f,
                       0.0001f, 0.3336f,
                       0.3334f, 0.3336f,
                       0.3334f, 0.0001f,
                       0.6666f, 0.3334f,
                       0.3334f, 0.3334f,
                       0.6666f, 0.3336f,
                       0.9999f, 0.6669f,
                       0.6666f, 0.6669f,
                       0.0001f, 0.3334f,
                       0.0001f, 0.0001f,
                       0.3334f, 0.0001f,
                       0.6666f, 0.3334f,
                       0.6666f, 0.0001f,
                       0.9999f, 0.0001f,
                       0.6666f, 0.6669f,
                       0.3334f, 0.6669f,
                       0.3334f, 0.3336f,
                       0.3334f, 0.6669f,
                       0.0001f, 0.6669f,
                       0.0001f, 0.3336f,
                       0.3334f, 0.0001f,
                       0.6666f, 0.0001f,
                       0.6666f, 0.3334f,
                       0.6666f, 0.3336f,
                       0.9999f, 0.3336f,
                       0.9999f, 0.6669f},
cubeNormals{ 0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
0.000000f,-0.000000f,1.000000f,
0.000000f,-0.000000f,1.000000f,
0.000000f,-0.000000f,1.000000f,
- 1.000000f,-0.000000f,-0.000000f,
- 1.000000f,-0.000000f,-0.000000f,
- 1.000000f,-0.000000f,-0.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
0.000000f,1.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
1.000000f,-0.000000f,0.000000f,
0.000000f,-0.000000f,1.000000f,
0.000000f,-0.000000f,1.000000f,
0.000000f,-0.000000f,1.000000f,
- 1.000000f,-0.000000f,-0.000000f,
- 1.000000f,-0.000000f,-0.000000f,
- 1.000000f,-0.000000f,-0.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f },
cubeTangents{ -1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
1.000000f,0.000000f,0.000001f,
1.000000f,0.000000f,0.000001f,
1.000000f,0.000000f,0.000001f,
0.000000f,-1.000000f,-0.000001f,
0.000000f,-1.000000f,-0.000001f,
0.000000f,-1.000000f,-0.000001f,
-1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
1.000000f,0.000000f,0.000001f,
1.000000f,0.000000f,0.000001f,
1.000000f,0.000000f,0.000001f,
-1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
-1.000000f,0.000000f,0.000000f,
1.000000f,0.000000f,0.000000f,
1.000000f,0.000000f,0.000000f,
1.000000f,0.000000f,0.000000f,
0.000001f,-1.000000f,-0.000000f,
0.000001f,-1.000000f,-0.000000f,
0.000001f,-1.000000f,-0.000000f,
-1.000000f,0.000000f,-0.000000f,
-1.000000f,0.000000f,-0.000000f,
-1.000000f,0.000000f,-0.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
1.000000f,-0.000000f,-0.000000f,
1.000000f,-0.000000f,-0.000000f,
1.000000f,-0.000000f,-0.000000f },
cubeBitangents{ -0.000000f,-0.000000f,-1.000000f,
- 0.000000f,-0.000000f,-1.000000f,
- 0.000000f,-0.000000f,-1.000000f,
0.000001f,0.000000f,-1.000000f,
0.000001f,0.000000f,-1.000000f,
0.000001f,0.000000f,-1.000000f,
0.000000f,0.000001f,-1.000000f,
0.000000f,0.000001f,-1.000000f,
0.000000f,0.000001f,-1.000000f,
- 0.000000f,-1.000000f,0.000000f,
- 0.000000f,-1.000000f,0.000000f,
- 0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
- 0.000000f,-0.000000f,-1.000000f,
- 0.000000f,-0.000000f,-1.000000f,
- 0.000000f,-0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,0.000000f,-1.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
0.000000f,-1.000000f,0.000000f,
- 0.000000f,-1.000000f,-0.000000f,
- 0.000000f,-1.000000f,-0.000000f,
- 0.000000f,-1.000000f,-0.000000f },
modelLoader(ModelLoader::GetInstance()),
modelChanged(false),
hitPoint(0.0f, 0.0f, 0.0f)
{
    setAttribute(Qt::WA_AlwaysStackOnTop, false);
    setAttribute(Qt::WA_AcceptTouchEvents, true);

    grabGesture(Qt::PanGesture);

    setAcceptDrops(true);

    modelLoader.Subscribe([&]() { update(); });

    if(layout() != nullptr)
    {
        //layout()->addWidget(errorList);
    }

    printf("mousePosition: %f %f\n", mousePosition[0], mousePosition[1]);

    // transformMatrix[0] = cosf(-viewRotation[1]);
    // transformMatrix[1] = 0.0f;
    // transformMatrix[2] = sinf(-viewRotation[1]);
    // transformMatrix[3] = viewPosition[0]*cosf(-viewRotation[1])+viewPosition[2]*sinf(-viewRotation[1]);
    // transformMatrix[4] = 0.0f;
    // transformMatrix[5] = 1.0f;
    // transformMatrix[6] = 0.0f;
    // transformMatrix[7] = viewPosition[1];
    // transformMatrix[8] = -sinf(-viewRotation[1]);
    // transformMatrix[9] = 0.0f;
    // transformMatrix[10] = cosf(-viewRotation[1]);
    // transformMatrix[11] = viewPosition[0]*-sinf(-viewRotation[1])+viewPosition[2]*cosf(-viewRotation[1]);
    // transformMatrix[12] = 0.0f;
    // transformMatrix[13] = 0.0f;
    // transformMatrix[14] = 0.0f;
    // transformMatrix[15] = 1.0f;

    // transformMatrix[0] = cosf(-viewRotation[1]);
    // transformMatrix[1] = 0.0f;
    // transformMatrix[2] = -sinf(-viewRotation[1]);
    // transformMatrix[3] = 0.0f;
    // transformMatrix[4] = 0.0f;
    // transformMatrix[5] = 1.0f;
    // transformMatrix[6] = 0.0f;
    // transformMatrix[7] = 0.0f;
    // transformMatrix[8] = sinf(-viewRotation[1]);
    // transformMatrix[9] = 0.0f;
    // transformMatrix[10] = cosf(-viewRotation[1]);
    // transformMatrix[11] = 0.0f;
    // transformMatrix[12] = viewPosition[0]*cosf(-viewRotation[1])+viewPosition[2]*sinf(-viewRotation[1]);
    // transformMatrix[13] = viewPosition[1];
    // transformMatrix[14] = viewPosition[0]*-sinf(-viewRotation[1])+viewPosition[2]*cosf(-viewRotation[1]);
    // transformMatrix[15] = 1.0f;

    calculateTransformMatrix(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,&transformMatrix[0]);

    printf("beginning transformMatrix\n");
    for(int counter = 0; counter < 4; counter++){
        printf("%f %f %f %f\n", transformMatrix[counter*4],transformMatrix[counter*4+1],transformMatrix[counter*4+2],transformMatrix[counter*4+3]);
    }

#if _DEBUG
    //errorList->AddError("Error: 1", ErrorList::MessageType::Error);
    //errorList->AddError("Warning: 2", ErrorList::MessageType::Warning);
    //errorList->AddError("Message: 3", ErrorList::MessageType::None);
#endif

    Vector<3> someVector{1.0f,0.0f,2.0f};
    Vector<3> someOtherVector{2.0f,4.0f,3.0f};

    Vector resultVector = someVector * someOtherVector;

    Matrix<4> someMatrix{1.0f,2.0f,3.0f,4.0f,5.0f,6.0f,7.0f,8.0f,9.0f,10.0f,11.0f,12.0f,13.0f,14.0f,15.0f,16.0f};
    Matrix<4> otherMatrix{2.0f,0.0f,0.0f,6.0f,0.0f,2.0f,0.0f,0.0f,0.0f,0.0f,2.0f,0.0f,0.0f,0.0f,0.0f,2.0f};

    Matrix resultMatrix = someMatrix * otherMatrix;

    Vector<4> fourElementsVector{16.0f,4.0f,8.0f,1.0f};
    Vector<4> fourElementsResultVector = otherMatrix * fourElementsVector;

    printf("fourElementsResultVector: %f %f %f %f\n", fourElementsResultVector[0],fourElementsResultVector[1],fourElementsResultVector[2],fourElementsResultVector[3]);

    Vector<3> threeElementsVector{5.0f,25.0f,6.0f};
    Vector threeElementsResultVector = otherMatrix * threeElementsVector;

    printf("threeElementsResultVector: %f %f %f\n", threeElementsResultVector[0],threeElementsResultVector[1],threeElementsResultVector[2]);

    printf("openGLWidget constructed\n");
}

OpenGLWidget::~OpenGLWidget(){
    //delete errorList;
}

void OpenGLWidget::OnDrawChanged(const QPointF mousePosition){
    printf("OpenGLWidget::OnDrawChanged\n");
    hitPoint.setX(mousePosition.x());
    hitPoint.setY(mousePosition.y());

    mouseDown = true;
//    makeCurrent();
//    paintGL();
    update();
    emit DrawChanged();
}

void OpenGLWidget::OnBrushChanged(const QImage& brushTexture){
    makeCurrent();
    brushShader.UseProgram();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, brushColorTexture);
    QImage newBrushTexture = brushTexture.mirrored(false, true);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const QSize brushTextureSize = brushTexture.size();
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, brushTextureSize.width(), brushTextureSize.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, newBrushTexture.constBits());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    //brushShader.ChangeUniform(1, nullptr, 1, GL_FALSE);
}

void OpenGLWidget::initializeGL() {
    initializeOpenGLFunctions();
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());

    printf("initializeGL\n");

    const int textureSize = 512;

    //#if 0
        // basic model renderer
    const char* vertexShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "in vec3 iPosition;\n"
        "in vec2 iTextureCoordinates;\n"
        "uniform mat4 viewMatrix;\n"
        "uniform mat4 perspectiveMatrix;\n"
        "out vec2 oTextureCoordinates;\n"
        "void main(){\n"
        "oTextureCoordinates = iTextureCoordinates;\n"
        "vec4 position = viewMatrix * vec4(iPosition, 1.0) * perspectiveMatrix;\n"
        "gl_Position = position;\n"
        "}";

    const char* fragmentShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "in vec2 oTextureCoordinates;\n"
        "uniform sampler2D baseColorTexture;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "vec4 color = texture(baseColorTexture, oTextureCoordinates);\n"
        "fragColor = color;\n"
        //"fragColor = vec4(1.0,0.0,0.0,1.0);\n"
        "}";

    defaultShader.InitializeGLFunctions(context());
    defaultShader.CreateProgram(vertexShaderSource, fragmentShaderSource);
    defaultShader.UseProgram();
    // defaultShader.AddAttribute(&triangle[0], 9, "iPosition", 3);
    defaultShader.AddAttribute(&cubeVertices[0], 108, "iPosition", 3);

    // defaultShader.AddAttribute(&triangleTextureCoordinates[0], 6, "iTextureCoordinates", 2);
    defaultShader.AddAttribute(&cubeTextureCoordinates[0], 72, "iTextureCoordinates", 2);

    glGenTextures(1, &baseColorTexture);
    printf("openglwidget baseColorTexture: %i\n", baseColorTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, baseColorTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    std::vector<unsigned char> data(4 * textureSize * textureSize);
    for (int counter = 0; counter < 4 * 512 * 512; counter += 4) {
        data[counter] = (unsigned char)0.0f;
        data[counter + 1] = (unsigned char)0.0f;
        data[counter + 2] = (unsigned char)255.0f;
        data[counter + 3] = (unsigned char)255.0f;
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, textureSize, textureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &data[0]);

    defaultShader.AddUniform(nullptr, 1, "baseColorTexture", GL_FALSE);

    defaultShader.AddUniform(&perspectiveMatrix[0], 16, "perspectiveMatrix", GL_FALSE);
    defaultShader.AddUniform(&transformMatrix[16], 16, "viewMatrix", GL_FALSE);
    // basic model renderer end
//#else
    // deferred rendering shader
    printf("DeferredObjectShader\n");
    const char* deferredObjectVertexShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "in vec3 position;\n"
        "in vec2 textureCoordinate;\n"
        "in vec3 normal;\n"
        "in vec3 tangent;\n"
        "in vec3 bitangent;\n"
        "out vec4 aPosition;\n"
        "out vec2 aTextureCoordinate;\n"
        "out mat3 tbnMatrix;\n"
        "uniform mat4 modelMatrix;\n"
        "uniform mat4 viewMatrix;\n"
        "uniform mat4 perspectiveMatrix;\n"
        "void main(){\n"
        // "aPosition = (modelMatrix * vec4(position, 1.0)) * viewMatrix;\n"
        "aPosition = viewMatrix * modelMatrix * vec4(position,1.0);\n"
        "aTextureCoordinate = textureCoordinate;\n"
        "vec4 transformedPosition =  aPosition * perspectiveMatrix;\n"
        "mat3 normalMatrix = mat3(viewMatrix * modelMatrix);\n"
        "mat3 objectToViewSpaceMatrix = transpose(inverse(mat3(normalMatrix)));\n"
        "vec3 viewSpaceNormal = normalize(objectToViewSpaceMatrix * normal);\n"
        "vec3 viewSpaceTangent = normalize(normalMatrix * tangent);\n"
        "vec3 viewSpaceBitangent = normalize(normalMatrix * bitangent);\n"
        "tbnMatrix = mat3(viewSpaceTangent, viewSpaceBitangent, viewSpaceNormal);\n"
        "gl_Position = transformedPosition;\n"
        "}";

    const char* deferredObjectFragmentShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "layout(location = 0)out vec4 albedoColor;\n"
        "layout(location = 1)out vec4 positionColor;\n"
        "layout(location = 2)out vec4 normalColor;\n"
        // "layout(location = 3)out vec4 heightColor;\n"
        "in vec4 aPosition;\n"
        "in vec2 aTextureCoordinate;\n"
        "in mat3 tbnMatrix;\n"
        "uniform sampler2D albedoTexture;\n"
        "uniform sampler2D normalTexture;\n"
        "uniform sampler2D heightTexture;\n"
        "void main(){\n"
        "float heightColor = texture(heightTexture, aTextureCoordinate).r;\n"
        "float beforeHeight = heightColor;\n"
        "vec2 currentTextureCoordinate = aTextureCoordinate;\n"
        "vec2 beforeTextureCoordinate = aTextureCoordinate;\n"
        "vec4 viewDirection = normalize(-aPosition);\n"
        "vec2 forwardTextureCoordinate = vec2(viewDirection.x/viewDirection.z, viewDirection.y/viewDirection.z);\n"
        "float currentHeight = 1.0;\n"
        "for(int counter = 0; counter < 20; counter++){\n"
            "if(heightColor >= currentHeight){\n"
                "break;"
            "}\n"
            "currentHeight -= 0.01;\n"
            "beforeTextureCoordinate = currentTextureCoordinate;\n"
            "currentTextureCoordinate -= forwardTextureCoordinate * 0.01;\n"
            "beforeHeight = heightColor;\n"
            "heightColor = texture(heightTexture, currentTextureCoordinate).r;\n"
        "}\n"
        "float weight = heightColor == beforeHeight ? 1.0 : heightColor / (heightColor - beforeHeight);\n"
        "vec2 finalTextureCoordinates = currentTextureCoordinate * (1.0-weight) + beforeTextureCoordinate * weight;\n"
        "albedoColor = vec4(texture(albedoTexture, currentTextureCoordinate).rgb, 1.0);\n"
        "positionColor = vec4(aPosition.xyz, 1.0);\n"
        "vec3 worldNormal = texture(normalTexture, currentTextureCoordinate).rgb * 2.0 - 1.0;\n"
        "normalColor = vec4(normalize(tbnMatrix * worldNormal),1.0);\n"
        "}";

    deferredObjectShader.InitializeGLFunctions(context());
    deferredObjectShader.CreateProgram(deferredObjectVertexShaderSource, deferredObjectFragmentShaderSource);
    deferredObjectShader.UseProgram();
    deferredObjectShader.AddAttribute(&cubeVertices[0], 108, "position", 3);
    deferredObjectShader.AddAttribute(&cubeTextureCoordinates[0], 72, "textureCoordinate", 2);
    deferredObjectShader.AddAttribute(&cubeNormals[0], 108, "normal", 3);
    deferredObjectShader.AddAttribute(&cubeTangents[0], 108, "tangent", 3);
    deferredObjectShader.AddAttribute(&cubeBitangents[0], 108, "bitangent", 3);

    const float modelMatrix[16] = { 1.0f,0.0f,0.0f,0.0f, 0.0f,1.0f,0.0f,0.0f, 0.0f,0.0f,1.0f,0.0f, 0.0f,0.0f,0.0f,1.0f };
    deferredObjectShader.AddUniform(&modelMatrix[0], 16, "modelMatrix", GL_FALSE);
    deferredObjectShader.AddUniform(&transformMatrix[0], 16, "viewMatrix", GL_FALSE);
    deferredObjectShader.AddUniform(&perspectiveMatrix[0], 16, "perspectiveMatrix", GL_FALSE);
    printf("albedoTexture\n");
    deferredObjectShader.AddUniform(nullptr, 1, "albedoTexture", GL_FALSE);
    glGenTextures(1, &baseColorTexture);
    printf("deferredObjectShader baseColorTexture: %i\n", baseColorTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, baseColorTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    //std::vector<unsigned char> data;
    //data.reserve(4 * textureSize * textureSize);
    //for (int counter = 0; counter < 4 * 512 * 512; counter += 4) {
    //    data.push_back((unsigned char)0.0f);
    //    data.push_back((unsigned char)0.0f);
    //    data.push_back((unsigned char)255.0f);
    //    data.push_back((unsigned char)255.0f);
    //}

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, textureSize, textureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &data[0]);

    printf("normalTexture\n");
    deferredObjectShader.AddUniform(nullptr, 1, "normalTexture", GL_FALSE);
    glGenTextures(1, &baseNormalTexture);
    printf("deferredObjectShader baseNormalTexture: %i\n", baseNormalTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, baseNormalTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    std::vector<unsigned char> defaultNormalTexture;
    defaultNormalTexture.reserve(4 * textureSize * textureSize);
    for (int counter = 0; counter < 4 * textureSize * textureSize; counter += 4) {
        defaultNormalTexture.push_back((unsigned char)128.0f);
        defaultNormalTexture.push_back((unsigned char)128.0f);
        defaultNormalTexture.push_back((unsigned char)255.0f);
        defaultNormalTexture.push_back((unsigned char)255.0f);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, textureSize, textureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &defaultNormalTexture[0]);
    glBindTexture(GL_TEXTURE_2D, 0);

    printf("Height Texture\n");
    deferredObjectShader.AddUniform(nullptr, 1, "heightTexture", GL_FALSE);
    glGenTextures(1, &baseHeightTexture);
    printf("deferredObjectShader baseHeightTexture: %i\n", baseHeightTexture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, baseHeightTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    std::vector<unsigned char> defaultHeightTexture;
    defaultHeightTexture.reserve(4 * textureSize * textureSize);
    for (int counter = 0; counter < 4 * textureSize * textureSize; counter += 4) {
        defaultHeightTexture.push_back((unsigned char)255.0f);
        defaultHeightTexture.push_back((unsigned char)255.0f);
        defaultHeightTexture.push_back((unsigned char)255.0f);
        defaultHeightTexture.push_back((unsigned char)255.0f);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, textureSize, textureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &defaultHeightTexture[0]);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &deferredCustomFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, deferredCustomFramebuffer);
    const GLenum buffers[] = { GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2 };
    glDrawBuffers(3, &buffers[0]);
    sharedRenderTextures.push_back(deferredObjectShader.AddSharedRenderTexture(width(), height(), sharedRenderTextures.size()));
    sharedRenderTextures.push_back(deferredObjectShader.AddSharedRenderTexture(width(), height(), sharedRenderTextures.size()));
    sharedRenderTextures.push_back(deferredObjectShader.AddSharedRenderTexture(width(), height(), sharedRenderTextures.size()));
    // sharedRenderTextures.push_back(deferredObjectShader.AddSharedRenderTexture(width(), height(), sharedRenderTextures.size()));
    customDepthTexture = deferredObjectShader.AddDepthTexture(width(), height());

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        printf("framebuffer not complete\n");
    } else {
        printf("framebuffer completed\n");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    //glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);

    printf("deferredPostProcessingShader\n");
    const char* deferredPostProcessingVertexShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "in vec3 position;\n"
        "in vec2 textureCoordinate;\n"
        "out vec2 aTextureCoordinate;\n"
        "void main(){\n"
            "aTextureCoordinate = textureCoordinate;\n"
            "gl_Position = vec4(position, 1.0);\n"
        "}";

    const char* deferredPostProcessingFragmentShaderSource = "#version 300 es\n"
        "precision highp float;\n"
        "in vec2 aTextureCoordinate;\n"
        "uniform sampler2D albedoTexture;\n"
        "uniform sampler2D positionTexture;\n"
        "uniform sampler2D normalTexture;\n"
        // "uniform sampler2D heightTexture;\n"
        "uniform vec3 viewSpaceLightPositions[3];\n"
        "out vec4 fragColor;\n"
        // light position needs to be in view position calculated on the cpu.
        //"const vec3 lightPositions[3] = vec3[3]( vec3(0.0,0.0,20.0), vec3(20.0,0.0,10.0), vec3(-20.0,0.0,10.0));\n"
        // "const vec3 lightPositions[3] = vec3[3]( vec3(14.0,12.0,14.0), vec3(-14.0,0.0,14.0), vec3(-10.0,18.0,-14.0));\n"
        "void main(){\n"
            "vec3 albedoColor = texture(albedoTexture, aTextureCoordinate).rgb;\n"
            "vec3 normalColor = normalize(texture(normalTexture, aTextureCoordinate).rgb);\n"
            "vec3 positionColor = texture(positionTexture, aTextureCoordinate).rgb;\n"
            // "vec3 heightColor = texture(heightTexture, aTextureCoordinate).rgb;\n"
            "vec3 totalLighting = albedoColor * 0.1;\n"
            "vec3 viewDir = normalize(-positionColor);\n"
            // "vec3 lightFragVector = vec3(0.0,0.0,0.0);\n"
            "for(int counter = 0; counter < 3; counter++){\n"
                "vec3 lightFragVector = normalize(viewSpaceLightPositions[counter] - positionColor);\n"
                // "vec3 lightFragVector = normalize(positionColor - viewSpaceLightPositions[counter]);\n"
                "float distance = length(viewSpaceLightPositions[counter] - positionColor);\n"
                "float lightDotNormal = max(dot(normalColor,lightFragVector),0.0);\n"
                "vec3 diffuse = albedoColor * lightDotNormal;\n"
                "vec3 specular = vec3(0.0);\n"
                "if(lightDotNormal > 0.0){\n"
                    "vec3 halfDir = normalize(viewDir + lightFragVector);\n"
                    "float spec = pow(max(dot(normalColor, halfDir), 0.0), 16.0);\n"
                    "specular = vec3(1.0,1.0,1.0) * spec;\n"
                "}\n"
                "totalLighting += diffuse + specular;\n"
                // "totalLighting = positionColor;\n"
                // "totalLighting = vec3(distance / 5.0);\n"
            "}\n"
            "fragColor = vec4(totalLighting,1.0);\n"
        "}";

    const float postProcessingQuadVertices[18] = { -1.0f,-1.0f,0.0f, -1.0f,1.0f,0.0f, 1.0f,1.0f,0.0f, -1.0f,-1.0f,0.0f, 1.0f,1.0f,0.0f, 1.0f,-1.0f,0.0f/*-0.5f,-0.5f,0.0f, -0.5f,0.5f,0.0f, 0.5f,0.5f,0.0f, -0.5f,-0.5f,0.0f, 0.5f,0.5f,0.0f, 0.5f,-0.5f,0.0f*/ };
    const float postProcessingQuadTextureCoordinates[12] = { 0.0f,0.0f, 0.0f,1.0f, 1.0f,1.0f, 0.0f,0.0f, 1.0f,1.0f, 1.0f,0.0f };

    deferredPostProcessingShader.InitializeGLFunctions(context());
    deferredPostProcessingShader.CreateProgram(deferredPostProcessingVertexShaderSource, deferredPostProcessingFragmentShaderSource);
    deferredPostProcessingShader.UseProgram();
    deferredPostProcessingShader.AddAttribute(&postProcessingQuadVertices[0], 18, "position", 3);
    deferredPostProcessingShader.AddAttribute(&postProcessingQuadTextureCoordinates[0], 12, "textureCoordinate", 2);

    deferredPostProcessingShader.AddUniform(nullptr, 1, "albedoTexture", GL_FALSE);
    deferredPostProcessingShader.AddUniform(nullptr, 1, "positionTexture", GL_FALSE);
    deferredPostProcessingShader.AddUniform(nullptr, 1, "normalTexture", GL_FALSE);
    // deferredPostProcessingShader.AddUniform(nullptr, 1, "heightTexture", GL_FALSE);

    // float viewSpaceLightPositions[9] = { lightPositions[0],lightPositions[1],lightPositions[2], lightPositions[3],lightPositions[4],lightPositions[5], lightPositions[6],lightPositions[7],lightPositions[8]};
    // viewSpaceLightPositions[0] = transformMatrix[0] * lightPositions[0] + transformMatrix[1] * lightPositions[1] + transformMatrix[2] * lightPositions[2] + transformMatrix[3];
    // viewSpaceLightPositions[1] = transformMatrix[4] * lightPositions[0] + transformMatrix[5] * lightPositions[1] + transformMatrix[6] * lightPositions[2] + transformMatrix[7];
    // viewSpaceLightPositions[2] = transformMatrix[8] * lightPositions[0] + transformMatrix[9] * lightPositions[1] + transformMatrix[10] * lightPositions[2] + transformMatrix[11];

    // viewSpaceLightPositions[3] = transformMatrix[0] * lightPositions[3] + transformMatrix[1] * lightPositions[4] + transformMatrix[2] * lightPositions[5] + transformMatrix[3];
    // viewSpaceLightPositions[4] = transformMatrix[4] * lightPositions[3] + transformMatrix[5] * lightPositions[4] + transformMatrix[6] * lightPositions[5] + transformMatrix[7];
    // viewSpaceLightPositions[5] = transformMatrix[8] * lightPositions[3] + transformMatrix[9] * lightPositions[4] + transformMatrix[10] * lightPositions[5] + transformMatrix[11];

    // printf("%f = %f * %f + %f * %f + %f * %f\n", viewSpaceLightPositions[3], transformMatrix[0], lightPositions[3], transformMatrix[1], lightPositions[4], transformMatrix[2], lightPositions[5]);
    // printf("%f = %f * %f + %f * %f + %f * %f\n", viewSpaceLightPositions[4], transformMatrix[3], lightPositions[3], transformMatrix[4], lightPositions[4], transformMatrix[5], lightPositions[5]);
    // printf("%f = %f * %f + %f * %f + %f * %f\n", viewSpaceLightPositions[5], transformMatrix[6], lightPositions[3], transformMatrix[7], lightPositions[4], transformMatrix[8], lightPositions[5]);

    // viewSpaceLightPositions[6] = transformMatrix[0] * lightPositions[6] + transformMatrix[1] * lightPositions[7] + transformMatrix[2] * lightPositions[8] + transformMatrix[3];
    // viewSpaceLightPositions[7] = transformMatrix[4] * lightPositions[6] + transformMatrix[5] * lightPositions[7] + transformMatrix[6] * lightPositions[8] + transformMatrix[7];
    // viewSpaceLightPositions[8] = transformMatrix[8] * lightPositions[6] + transformMatrix[9] * lightPositions[7] + transformMatrix[10] * lightPositions[8] + transformMatrix[11];

    // for(int counter = 0; counter < 4; counter++){
    //     printf("%f %f %f %f\n", transformMatrix[counter*4],transformMatrix[counter*4+1],transformMatrix[counter*4+2],transformMatrix[counter*4+3]);
    // }
    // printf("viewSpaceLightPosition: %f %f %f, %f %f %f, %f %f %f\n", viewSpaceLightPositions[0],viewSpaceLightPositions[1],viewSpaceLightPositions[2], viewSpaceLightPositions[3],viewSpaceLightPositions[4],viewSpaceLightPositions[5],viewSpaceLightPositions[6],viewSpaceLightPositions[7],viewSpaceLightPositions[8]);

    Vector<3> lightPosition1{lightPositions[0],lightPositions[1],lightPositions[2]};
    Vector viewSpaceLightPosition1 = transformMatrix * lightPosition1;

    Vector<3> lightPosition2{lightPositions[3],lightPositions[4],lightPositions[5]};
    Vector viewSpaceLightPosition2 = transformMatrix * lightPosition2;

    Vector<3> lightPosition3{lightPositions[6],lightPositions[7],lightPositions[8]};
    Vector viewSpaceLightPosition3 = transformMatrix * lightPosition3;
    printf("lightPosition3ViewSPace: %f %f %f\n", viewSpaceLightPosition3.data[0], viewSpaceLightPosition3.data[1], viewSpaceLightPosition3.data[2]);

    const Vector<3> viewSpaceLightPositions[3] = {viewSpaceLightPosition1,viewSpaceLightPosition2,viewSpaceLightPosition3};

    deferredPostProcessingShader.AddUniform(&viewSpaceLightPositions[0].data[0], 3, "viewSpaceLightPositions", GL_FALSE, 3);

    glBindVertexArray(0);
    // deferred rendering shader end
//#endif
    // brush rendering
    const char* brushVertexShaderSource = "#version 300 es\n"
                                            "precision highp float;\n"
                                            "in vec2 position;\n"
                                            "in vec2 textureCoordinates;\n"
                                            "uniform vec2 mouseClickPosition;\n"
                                            "out vec4 colorHelper;\n"
                                            "out vec2 aTextureCoordinates;\n"
                                            "void main(){\n"
                                                "aTextureCoordinates = textureCoordinates;\n"
                                                "vec2 brushPosition = position*0.1 + mouseClickPosition;\n"
                                                "colorHelper = vec4(brushPosition, 0.0, 1.0);\n"
                                                "gl_Position = vec4(brushPosition, 0.0, 1.0);\n"
                                            "}";

    const char* brushFragmentShaderSource = "#version 300 es\n"
                                              "precision highp float;\n"
                                              "in vec4 colorHelper;"
                                              "uniform sampler2D brushColorTexture;\n"
                                              "in vec2 aTextureCoordinates;\n"
                                              "layout (location = 0)out vec4 fragColor;\n"
                                              "void main(){\n"
                                                  "vec4 color = texture(brushColorTexture, aTextureCoordinates);\n"
                                                  "fragColor = color;\n;"//vec4(colorHelper);\n"
                                              "}";

    const float brushQuadVertices[12] = {-1.0f,-1.0f, 1.0f,1.0f, 1.0f,-1.0f,
                                   -1.0f,-1.0f, -1.0f,1.0f, 1.0f,1.0f};

    const float brushTextureCoordinates[12] = {0.0f,0.0f, 1.0f,1.0f, 1.0f,0.0f,
                                         0.0f,0.0f, 0.0f,1.0f, 1.0f,1.0f};

    brushShader.InitializeGLFunctions(context());
    brushShader.CreateProgram(brushVertexShaderSource, brushFragmentShaderSource);
    brushShader.UseProgram();
    brushShader.AddAttribute(&brushQuadVertices[0], 12, "position", 2);
    brushShader.AddAttribute(&brushTextureCoordinates[0], 12, "textureCoordinates", 2);

    const float mousePosition[2] = {0.0f,0.0f};

    brushShader.AddUniform(&mousePosition[0], 2, "mouseClickPosition", GL_FALSE);

    glGenFramebuffers(1, &backFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, baseColorTexture);

    std::vector<unsigned char> data2;
    data2.reserve(4 * textureSize * textureSize);
    for (int counter = 0; counter < 4 * 512 * 512; counter += 4) {
        data2.push_back((unsigned char)0.0f);
        data2.push_back((unsigned char)255.0f);
        data2.push_back((unsigned char)255.0f);
        data2.push_back((unsigned char)255.0f);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, textureSize, textureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &data2[0]);

    glGenTextures(1, &brushColorTexture);
    printf("brushColorTextureID: %i\n", brushColorTexture);
    //glActiveTexture(GL_TEXTURE1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, brushColorTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    const int brushTextureSize = 128;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, brushTextureSize, brushTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, &data[0]);

    brushShader.AddUniform(nullptr, 1, "brushColorTexture", GL_FALSE);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, baseColorTexture, 0);
    const GLenum drawBuffers[1] = {GL_COLOR_ATTACHMENT0};
    glDrawBuffers(1, &drawBuffers[0]);

    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE){
        //errorList->AddError("Framebuffer incomplete", ErrorList::MessageType::Error);
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    //glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
}

void OpenGLWidget::paintGL(){
    printf("paintGL: %s\n", mouseDown ? "true" : "false");

    if(mouseDown){
        printf("============== mouseDown ===============\n");
        glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
        glViewport(0, 0, 512, 512);
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        // attach albedo or normal based which to draw to
        if (renderMode == RenderMode::Albedo || renderMode == RenderMode::PBR) {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, baseColorTexture, 0);
        }else if(renderMode == RenderMode::Normal) {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, baseNormalTexture, 0);
        }else if(renderMode == RenderMode::Height){
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, baseHeightTexture, 0);
        }
        const GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT0 };
        glDrawBuffers(1, &drawBuffers[0]);

        brushShader.UseProgram();
        brushShader.BindVAO();
        const float hitPointTemp[2] = {hitPoint.x(), hitPoint.y()};
        printf("OpenGLWidget::paintGL hitPointTemp: %f %f\n", hitPointTemp[0], hitPointTemp[1]);
        brushShader.ChangeUniform(0, &hitPointTemp[0], 2, GL_FALSE);
        //glActiveTexture(GL_TEXTURE1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, brushColorTexture);
#if defined(__EMSCRIPTEN__)
        glUniform1i(2, 0);
#else
        glUniform1i(0, 0);
#endif

        glDrawArrays(GL_TRIANGLES, 0, 6);

        const GLuint glError = glGetError();
        printf("glGetError: %i\n", glError);

        glDisable(GL_BLEND);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindVertexArray(0);
        mouseDown = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glViewport(0, 0, viewWidth, viewHeight);

    if (modelLoader.ModelChanged) {
//#if 0
        defaultShader.ChangeAttribute(0, modelLoader.GetVertices(), modelLoader.GetVerticesSize(), "iPosition", 3);
        defaultShader.ChangeAttribute(1, modelLoader.GetTextureCoordinates(), modelLoader.GetTextureCoordinatesSize(), "iTextureCoordinates", 2);
        //#else
        deferredObjectShader.ChangeAttribute(0, modelLoader.GetVertices(), modelLoader.GetVerticesSize(), "position", 3);
        deferredObjectShader.ChangeAttribute(1, modelLoader.GetTextureCoordinates(), modelLoader.GetTextureCoordinatesSize(), "textureCoordinates", 2);
        deferredObjectShader.ChangeAttribute(2, modelLoader.GetNormals(), modelLoader.GetVerticesSize(), "normal", 3);
        deferredObjectShader.ChangeAttribute(3, modelLoader.GetTangents(), modelLoader.GetVerticesSize(), "tangent", 3);
        deferredObjectShader.ChangeAttribute(4, modelLoader.GetBitangents(), modelLoader.GetVerticesSize(), "bitangent", 3);
//#endif
        modelLoader.ModelChanged = false;
        printf("modelSize: %i\n", modelLoader.ModelSize);
    }

//#if 0
    //printf("----------------------\n");
    if (renderMode != RenderMode::PBR) {
        defaultShader.UseProgram();
        defaultShader.BindVAO();
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);

        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        defaultShader.ChangeUniform(1, &perspectiveMatrix[0], 16, GL_FALSE);
        defaultShader.ChangeUniform(2, &transformMatrix[0], 16, GL_FALSE);

        glActiveTexture(GL_TEXTURE0);
        if (renderMode == RenderMode::Albedo) {
            glBindTexture(GL_TEXTURE_2D, baseColorTexture);
            glUniform1i(1,0);
        } else if (renderMode == RenderMode::Normal) {
            glBindTexture(GL_TEXTURE_2D, baseNormalTexture);
            glUniform1i(1,0);
        } else if (renderMode == RenderMode::Height){
            glBindTexture(GL_TEXTURE_2D, baseHeightTexture);
            glUniform1i(1,0);
        }

        glDrawArrays(GL_TRIANGLES, 0, modelLoader.ModelSize);
        //glDrawArraysInstanced(GL_TRIANGLES, 0, modelSize, 1);

        glDisable(GL_CULL_FACE);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindVertexArray(0);
    } else {
        //#else
            // deferred rendering
        printf("deferredObjectShader\n");
        glBindFramebuffer(GL_FRAMEBUFFER, deferredCustomFramebuffer);
        glViewport(0, 0, viewWidth, viewHeight);

        const GLenum buffers[] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2 };
        glDrawBuffers(3, &buffers[0]);

        deferredObjectShader.UseProgram();
        deferredObjectShader.BindVAO();

        const float identity[16] = { 1.0f,0.0f,0.0f,0.0f, 0.0f,1.0f,0.0f,0.0f, 0.0f,0.0f,1.0f,0.0f, 0.0f,0.0f,0.0f,1.0f };
        deferredObjectShader.ChangeUniform(0, &identity[0], 16, GL_FALSE);
        deferredObjectShader.ChangeUniform(1, &transformMatrix[0], 16, GL_FALSE);
        deferredObjectShader.ChangeUniform(2, &perspectiveMatrix[0], 16, GL_FALSE);
        //deferredObjectShader.ChangeUniform(3, nullptr, 1, GL_FALSE);

        // this needs to be somewhere else but fine for now
        // float viewSpaceLightPosition1[3] = { lightPositions[0],lightPositions[1],lightPositions[2]};
        // viewSpaceLightPosition1[0] = transformMatrix[0] * lightPositions[0] + transformMatrix[1] * lightPositions[1] + transformMatrix[2] * lightPositions[2] + transformMatrix[3];
        // viewSpaceLightPosition1[1] = transformMatrix[4] * lightPositions[0] + transformMatrix[5] * lightPositions[1] + transformMatrix[6] * lightPositions[2] + transformMatrix[7];
        // viewSpaceLightPosition1[2] = transformMatrix[8] * lightPositions[0] + transformMatrix[9] * lightPositions[1] + transformMatrix[10] * lightPositions[2] + transformMatrix[11];

        // float viewSpaceLightPosition2[3] = { lightPositions[3],lightPositions[4],lightPositions[5]};
        // viewSpaceLightPosition2[0] = transformMatrix[0] * lightPositions[3] + transformMatrix[1] * lightPositions[4] + transformMatrix[2] * lightPositions[5] + transformMatrix[3];
        // viewSpaceLightPosition2[1] = transformMatrix[4] * lightPositions[3] + transformMatrix[5] * lightPositions[4] + transformMatrix[6] * lightPositions[5] + transformMatrix[7];
        // viewSpaceLightPosition2[2] = transformMatrix[8] * lightPositions[3] + transformMatrix[9] * lightPositions[4] + transformMatrix[10] * lightPositions[5] + transformMatrix[11];

        // float viewSpaceLightPosition3[3] = { lightPositions[6],lightPositions[7],lightPositions[8]};
        // viewSpaceLightPosition3[0] = transformMatrix[0] * lightPositions[6] + transformMatrix[1] * lightPositions[7] + transformMatrix[2] * lightPositions[8] + transformMatrix[3];
        // viewSpaceLightPosition3[1] = transformMatrix[4] * lightPositions[6] + transformMatrix[5] * lightPositions[7] + transformMatrix[6] * lightPositions[8] + transformMatrix[7];
        // viewSpaceLightPosition3[2] = transformMatrix[8] * lightPositions[6] + transformMatrix[9] * lightPositions[7] + transformMatrix[10] * lightPositions[8] + transformMatrix[11];

        // printf("viewSpaceLightPositions: %f %f %f\n", viewSpaceLightPosition1[0],viewSpaceLightPosition1[1],viewSpaceLightPosition1[2]);

        // this needs a fix, this will probably break when I change the deferred shader
#if defined(__EMSCRIPTEN__)
        glUniform1i(4, 0);
#else
        glUniform1i(0, 0);
#endif
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, baseColorTexture);
        // printf("baseColorTexture: %i\n", baseColorTexture);

#if defined(__EMSCRIPTEN__)
        glUniform1i(5, 1);
#else
        glUniform1i(3, 1);
#endif
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, baseNormalTexture);
        // printf("baseNormalTexture: %i\n", baseNormalTexture);

#if defined(__EMSCRIPTEN__)
        glUniform1i(6, 2);
#else
        glUniform1i(1, 2);
#endif
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, baseHeightTexture);
        // printf("baseHeigthTexture: %i\n", baseHeightTexture);

        deferredObjectShader.BindTextures();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_DEPTH_TEST);
        glDrawArrays(GL_TRIANGLES, 0, modelLoader.ModelSize);
        glDisable(GL_DEPTH_TEST);

        glBindTexture(GL_TEXTURE_2D, 0);

        //printf("deferredPostProcessingShader\n");
        glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
        glViewport(0, 0, viewWidth, viewHeight);
        deferredPostProcessingShader.UseProgram();
        deferredPostProcessingShader.BindVAO();

        Vector<3> lightPosition1{lightPositions[0],lightPositions[1],lightPositions[2]};
        Vector viewSpaceLightPosition1 = transformMatrix * lightPosition1;

        Vector<3> lightPosition2{lightPositions[3],lightPositions[4],lightPositions[5]};
        Vector viewSpaceLightPosition2 = transformMatrix * lightPosition2;

        Vector<3> lightPosition3{lightPositions[6],lightPositions[7],lightPositions[8]};
        Vector viewSpaceLightPosition3 = transformMatrix * lightPosition3;
        // printf("transformMatrix\n");
        // printf("%f %f %f %f\n", transformMatrix[0],transformMatrix[1],transformMatrix[2],transformMatrix[3]);
        // printf("%f %f %f %f\n", transformMatrix[4],transformMatrix[5],transformMatrix[6],transformMatrix[7]);
        // printf("%f %f %f %f\n", transformMatrix[8],transformMatrix[9],transformMatrix[10],transformMatrix[11]);
        // printf("%f %f %f %f\n", transformMatrix[12],transformMatrix[13],transformMatrix[14],transformMatrix[15]);

        deferredPostProcessingShader.ChangeUniform("viewSpaceLightPositions[0]", &viewSpaceLightPosition1[0], 3, GL_FALSE);
        deferredPostProcessingShader.ChangeUniform("viewSpaceLightPositions[1]", &viewSpaceLightPosition2[0], 3, GL_FALSE);
        deferredPostProcessingShader.ChangeUniform("viewSpaceLightPositions[2]", &viewSpaceLightPosition3[0], 3, GL_FALSE);

        deferredPostProcessingShader.BindSharedTextures(sharedRenderTextures);

        glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
//#endif
}

bool OpenGLWidget::event(QEvent* event){
    if(event->type() == QEvent::MouseButtonPress){
        QMouseEvent* const mouseEvent = static_cast<QMouseEvent*>(event);
        const float devicePixelRatioValue = (float)devicePixelRatioF();
        mousePosition[0] = 2.0f * ((float)mouseEvent->pos().x()* devicePixelRatioValue)/viewWidth - 1.0f;
        mousePosition[1] = 1.0f - 2.0f * ((float)mouseEvent->pos().y()* devicePixelRatioValue)/viewHeight;
//        printf("mousePosition: %f %f\n", mousePosition[0], mousePosition[1]);

#if _DEBUG
        //errorList->AddError(QString("mousePosition: %1 %2").arg(mousePosition[0]).arg(mousePosition[1]), ErrorList::None);
#endif

        if(!(mouseEvent->modifiers() & Qt::ShiftModifier) && mouseEvent->buttons() == Qt::LeftButton){
//            printf("ViewportSize: %i %i\n", width, height);
//            printf("MouseButtonPress: %i %i\n", mouseEvent->pos().x(), mouseEvent->pos().y());

            mouseDown = true;
            float distance = std::numeric_limits<float>().infinity();
//            raycast(&mousePosition[0], &triangle[0], &triangleTextureCoordinates[0], hitPoint);
            if (modelLoader.GetVerticesSize() == 0) {
                for (int i = 0; i < 12; i++) {
                    const float triangleVertices[9] = { cubeVertices[i * 9],cubeVertices[i * 9 + 1],cubeVertices[i * 9 + 2],
                                                       cubeVertices[i * 9 + 3],cubeVertices[i * 9 + 4],cubeVertices[i * 9 + 5],
                                                       cubeVertices[i * 9 + 6],cubeVertices[i * 9 + 7],cubeVertices[i * 9 + 8] };
                    const float triangleTextureCoordinates[6] = { cubeTextureCoordinates[i * 6],cubeTextureCoordinates[i * 6 + 1],
                                                                 cubeTextureCoordinates[i * 6 + 2],cubeTextureCoordinates[i * 6 + 3],
                                                                 cubeTextureCoordinates[i * 6 + 4],cubeTextureCoordinates[i * 6 + 5] };
                    // this needs quadtree optimization
                    OpenGLWidget::raycast(&mousePosition[0], &triangleVertices[0], &triangleTextureCoordinates[0], hitPoint, distance);
                }
            } else {
                if (modelLoader.GetTextureCoordinatesSize() == 0) {
                    return true;
                }

                // the size needs to be fixed I loop over multiple vertices at once
                //for (int counter = 0; counter < modelLoader.ModelSize/3; counter++) {
                //    const float triangleVertices[9] = { modelLoader.GetVertices()[counter * 9],modelLoader.GetVertices()[counter * 9 + 1],modelLoader.GetVertices()[counter * 9 + 2],
                //                                        modelLoader.GetVertices()[counter * 9 + 3],modelLoader.GetVertices()[counter * 9 + 4],modelLoader.GetVertices()[counter * 9 + 5],
                //                                        modelLoader.GetVertices()[counter * 9 + 6] ,modelLoader.GetVertices()[counter * 9 + 7] ,modelLoader.GetVertices()[counter * 9 + 8] };

                //    const float triangleTextureCoordinates[6] = { modelLoader.GetTextureCoordinates()[counter * 6], modelLoader.GetTextureCoordinates()[counter * 6 + 1],modelLoader.GetTextureCoordinates()[counter * 6 + 2],
                //                                                    modelLoader.GetTextureCoordinates()[counter * 6 + 3],modelLoader.GetTextureCoordinates()[counter * 6 + 4],modelLoader.GetTextureCoordinates()[counter * 6 + 5] };

                //    OpenGLWidget::raycast(&mousePosition[0], &triangleVertices[0], &triangleTextureCoordinates[0], hitPoint, distance);
                //}

                std::stack<BvhTree::Node*> nodeStack;
                std::vector<BvhTree::Node*> finalNodeVector;
                nodeStack.push(&modelLoader.bvhTree->rootNode);
                float distance = std::numeric_limits<float>().infinity();
                while (!nodeStack.empty()) {
                    BvhTree::Node* node = nodeStack.top();
                    nodeStack.pop();

                    if (OpenGLWidget::raycast(&mousePosition[0], &node->mins[0], &node->maxs[0], distance)) {
                        //printf("ray on aabb raycast true\n");
                        if (node->left != nullptr) {
                            nodeStack.push(node->left);
                        }
                        if (node->right != nullptr) {
                            nodeStack.push(node->right);
                        }

                        if (node->left == nullptr && node->right == nullptr) {
                            finalNodeVector.push_back(node);
                        }
                    }
                }

                //int index = 0;
                //float distance = 0.0f;
                //std::vector<BvhTree::Node*> finalNodeVector;
                //std::vector<BvhTree::Node>& bvhNodes = modelLoader.bvhTree.nodes;
                //printf("nodesSize: %i\n", bvhNodes.size());
                //std::stack<int> nodeIndexStack;
                //nodeIndexStack.push(0);
                //while (!nodeIndexStack.empty()) {
                //    BvhTree::Node& node = bvhNodes[nodeIndexStack.top()];
                //    nodeIndexStack.pop();

                //    printf("mins: %f %f %f maxs: %f %f %f\n", node.mins[0], node.mins[1], node.mins[2], node.maxs[0], node.maxs[1], node.maxs[2]);
                //    if (OpenGLWidget::raycast(&mousePosition[0], node.mins, node.maxs, index, distance)) {
                //        if (node.leftIndex != -1) {
                //            nodeIndexStack.push(node.leftIndex);
                //        }
                //        if (node.rightIndex != -1) {
                //            nodeIndexStack.push(node.rightIndex);
                //        }

                //        if (node.leftIndex == -1 && node.rightIndex == -1) {
                //            finalNodeVector.push_back(&node);
                //        }
                //    }
                //}

                if (!finalNodeVector.empty()) {
                    //printf("finalNodeVectorSize: %zi\n", finalNodeVector.size());
                    for (BvhTree::Node* finalNode : finalNodeVector) {
                        for (const int& index : finalNode->indices) {
                            //printf("index: %i\n", index);
                            const float triangle[9] = { modelLoader.GetVertices()[index * 9],modelLoader.GetVertices()[index * 9 + 1],modelLoader.GetVertices()[index * 9 + 2],
                                                        modelLoader.GetVertices()[index * 9 + 3],modelLoader.GetVertices()[index * 9 + 4],modelLoader.GetVertices()[index * 9 + 5],
                                                        modelLoader.GetVertices()[index * 9 + 6] ,modelLoader.GetVertices()[index * 9 + 7] ,modelLoader.GetVertices()[index * 9 + 8] };

                            //printf("%f %f %f/%f %f %f/%f %f %f\n", triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5], triangle[6], triangle[7], triangle[8]);

                            const float triangleTextureCoordinates[6] = { modelLoader.GetTextureCoordinates()[index * 6], modelLoader.GetTextureCoordinates()[index * 6 + 1],modelLoader.GetTextureCoordinates()[index * 6 + 2],
                                                                            modelLoader.GetTextureCoordinates()[index * 6 + 3],modelLoader.GetTextureCoordinates()[index * 6 + 4],modelLoader.GetTextureCoordinates()[index * 6 + 5] };

                            //printf("%f %f/%f %f/%f %f\n", triangleTextureCoordinates[0], triangleTextureCoordinates[1], triangleTextureCoordinates[2], triangleTextureCoordinates[3], triangleTextureCoordinates[4], triangleTextureCoordinates[5]);

                            OpenGLWidget::raycast(&mousePosition[0], &triangle[0], &triangleTextureCoordinates[0], hitPoint, distance);
                        }
                    }
                }
            }

            update();
            emit DrawChanged();
        }else if(mouseEvent->buttons() == Qt::MiddleButton){
            printf("MiddleButton\n");
        }

        return true;
    }else if(event->type() == QEvent::MouseMove){
        printf("MouseMove\n");
        if(QMouseEvent* const mouseEvent = static_cast<QMouseEvent*>(event)){
            if(mouseEvent->buttons() == Qt::MiddleButton ||
                       (mouseEvent->modifiers() & Qt::ShiftModifier && mouseEvent->buttons() == Qt::LeftButton)){
            //    printf("move MiddleButton\n");
                const float mousex = 2.0f * (float)mouseEvent->pos().x()/viewWidth - 1.0f;
                const float mousey = 1.0f - 2.0f * (float)mouseEvent->pos().y()/viewHeight;
//                printf("mousex: %f mousey: %f\n", mousex, mousey);
                const float moveDirection[2] = {mousex - mousePosition[0], mousey - mousePosition[1]};
                viewRotation[0] -= moveDirection[1];
                viewRotation[1] -= moveDirection[0];
                if(viewRotation[0] > 1.55334f){
                    viewRotation[0] = 1.55334f;
                }else if(viewRotation[0] < -1.55334f){
                    viewRotation[0] = -1.55334f;
                }
                if(viewRotation[1] > 6.28318530718f){
                    viewRotation[1] = viewRotation[1] - 6.28318530718f;
                }else if(viewRotation[1] < 6.28318530718f){
                    viewRotation[1] = viewRotation[1] + 6.28318530718f;
                }
                printf("viewRotation: %f %f\n", viewRotation[0], viewRotation[1]);

                calculateTransformMatrix(0.0f, 0.0f, 0.0f, viewRotation[0], viewRotation[1], viewRotation[2], &transformMatrix[0]);

//                printf("moveDirection: %f %f - %f\n", moveDirection[0], mousex, mousePosition[0]);
            }else if(!(mouseEvent->modifiers() & Qt::ShiftModifier) && mouseEvent->buttons() == Qt::LeftButton){
                mouseDown = true;
                float distance = std::numeric_limits<float>().infinity();
//                raycast(&mousePosition[0], &triangle[0], &triangleTextureCoordinates[0], hitPoint);
                if (modelLoader.GetVerticesSize() == 0) {
                    for (int i = 0; i < 12; i++) {
                        const float triangleVertices[9] = { cubeVertices[i * 9],cubeVertices[i * 9 + 1],cubeVertices[i * 9 + 2],
                                                           cubeVertices[i * 9 + 3],cubeVertices[i * 9 + 4],cubeVertices[i * 9 + 5],
                                                           cubeVertices[i * 9 + 6],cubeVertices[i * 9 + 7],cubeVertices[i * 9 + 8] };
                        const float triangleTextureCoordinates[6] = { cubeTextureCoordinates[i * 6],cubeTextureCoordinates[i * 6 + 1],
                                                                     cubeTextureCoordinates[i * 6 + 2],cubeTextureCoordinates[i * 6 + 3],
                                                                     cubeTextureCoordinates[i * 6 + 4],cubeTextureCoordinates[i * 6 + 5] };
                        // this needs quadtree optimization
                        OpenGLWidget::raycast(&mousePosition[0], &triangleVertices[0], &triangleTextureCoordinates[0], hitPoint, distance);
                    }
                } else {
                    if (modelLoader.GetTextureCoordinatesSize() == 0) {
                        return true;
                    }

                    // this needs to be fixed I loop over multiple vertices at once
                    //for (int counter = 0; counter < modelLoader.ModelSize/3; counter++) {
                    //    const float triangleVertices[9] = { modelLoader.GetVertices()[counter * 9],modelLoader.GetVertices()[counter * 9 + 1],modelLoader.GetVertices()[counter * 9 + 2],
                    //                                        modelLoader.GetVertices()[counter * 9 + 3],modelLoader.GetVertices()[counter * 9 + 4],modelLoader.GetVertices()[counter * 9 + 5],
                    //                                        modelLoader.GetVertices()[counter * 9 + 6] ,modelLoader.GetVertices()[counter * 9 + 7] ,modelLoader.GetVertices()[counter * 9 + 8] };

                    //    const float triangleTextureCoordinates[6] = { modelLoader.GetTextureCoordinates()[counter * 6], modelLoader.GetTextureCoordinates()[counter * 6 + 1],modelLoader.GetTextureCoordinates()[counter * 6 + 2],
                    //                                                    modelLoader.GetTextureCoordinates()[counter * 6 + 3],modelLoader.GetTextureCoordinates()[counter * 6 + 4],modelLoader.GetTextureCoordinates()[counter * 6 + 5] };

                    //    OpenGLWidget::raycast(&mousePosition[0], &triangleVertices[0], &triangleTextureCoordinates[0], hitPoint, distance);
                    //}

                    BvhTree::Node* node = nullptr;
                    std::stack<BvhTree::Node*> nodeStack;
                    std::vector<BvhTree::Node*> finalNodeVector;
                    nodeStack.push(&modelLoader.bvhTree->rootNode);
                    float distance = std::numeric_limits<float>().infinity();
                    while (!nodeStack.empty()) {
                        node = nodeStack.top();
                        nodeStack.pop();

                        if (OpenGLWidget::raycast(&mousePosition[0], &node->mins[0], &node->maxs[0], distance)) {
                            //printf("ray on aabb raycast true\n");
                            if (node->left != nullptr) {
                                nodeStack.push(node->left);
                            }
                            if (node->right != nullptr) {
                                nodeStack.push(node->right);
                            }

                            if (node->left == nullptr && node->right == nullptr) {
                                finalNodeVector.push_back(node);
                            }
                        }
                    }

                    //int index = 0;
                    //float distance = 0.0f;
                    //std::vector<BvhTree::Node*> finalNodeVector;
                    //std::vector<BvhTree::Node>& bvhNodes = modelLoader.bvhTree.nodes;
                    //printf("nodesSize: %i\n", bvhNodes.size());
                    //std::stack<int> nodeIndexStack;
                    //nodeIndexStack.push(0);
                    //while (!nodeIndexStack.empty()) {
                    //    BvhTree::Node& node = bvhNodes[nodeIndexStack.top()];
                    //    nodeIndexStack.pop();

                    //    //printf("mins: %f %f %f maxs: %f %f %f\n", node.mins[0], node.mins[1], node.mins[2], node.maxs[0], node.maxs[1], node.maxs[2]);
                    //    if (OpenGLWidget::raycast(&mousePosition[0], node.mins, node.maxs, index, distance)) {
                    //        if (node.leftIndex != -1) {
                    //            nodeIndexStack.push(node.leftIndex);
                    //        }
                    //        if (node.rightIndex != -1) {
                    //            nodeIndexStack.push(node.rightIndex);
                    //        }

                    //        if (node.leftIndex == -1 && node.rightIndex == -1) {
                    //            finalNodeVector.push_back(&node);
                    //        }
                    //    }
                    //}

                    if (!finalNodeVector.empty()) {
                        //printf("finalNodeVectorSize: %zi\n", finalNodeVector.size());
                        for (BvhTree::Node* finalNode : finalNodeVector) {
                            for (const int& index : finalNode->indices) {
                                //printf("index: %i\n", index);
                                const float triangle[9] = { modelLoader.GetVertices()[index * 9],modelLoader.GetVertices()[index * 9 + 1],modelLoader.GetVertices()[index * 9 + 2],
                                                            modelLoader.GetVertices()[index * 9 + 3],modelLoader.GetVertices()[index * 9 + 4],modelLoader.GetVertices()[index * 9 + 5],
                                                            modelLoader.GetVertices()[index * 9 + 6] ,modelLoader.GetVertices()[index * 9 + 7] ,modelLoader.GetVertices()[index * 9 + 8] };

                                //printf("%f %f %f/%f %f %f/%f %f %f\n", triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5], triangle[6], triangle[7], triangle[8]);

                                const float triangleTextureCoordinates[6] = { modelLoader.GetTextureCoordinates()[index * 6], modelLoader.GetTextureCoordinates()[index * 6 + 1],modelLoader.GetTextureCoordinates()[index * 6 + 2],
                                                                                modelLoader.GetTextureCoordinates()[index * 6 + 3],modelLoader.GetTextureCoordinates()[index * 6 + 4],modelLoader.GetTextureCoordinates()[index * 6 + 5] };

                                //printf("%f %f/%f %f/%f %f\n", triangleTextureCoordinates[0], triangleTextureCoordinates[1], triangleTextureCoordinates[2], triangleTextureCoordinates[3], triangleTextureCoordinates[4], triangleTextureCoordinates[5]);

                                OpenGLWidget::raycast(&mousePosition[0], &triangle[0], &triangleTextureCoordinates[0], hitPoint, distance);
                            }
                        }
                    }
                }

                update();
                emit DrawChanged();
            }

            const float devicePixelRatioValue = (float)devicePixelRatioF();
            mousePosition[0] = 2.0f * ((float)mouseEvent->pos().x() * devicePixelRatioValue) / viewWidth - 1.0f;
            mousePosition[1] = 1.0f - 2.0f * ((float)mouseEvent->pos().y() * devicePixelRatioValue) / viewHeight;
            update();

            return true;
        }
    }else if(event->type() == QEvent::MouseButtonRelease){
        mouseDown = false;
        return true;
    }else if(event->type() == QEvent::Gesture){
        if(QGestureEvent* const gestureEvent = static_cast<QGestureEvent*>(event)){
            if(QPanGesture* const pan = static_cast<QPanGesture*>(gestureEvent->gesture(Qt::PanGesture))){
                viewRotation[0] += pan->delta().y();
                viewRotation[1] += pan->delta().x();
                update();
                return true;
            }else if(QPinchGesture* const pinch = static_cast<QPinchGesture*>(gestureEvent->gesture(Qt::PinchGesture))){
                distance = pinch->totalScaleFactor();

                calculateTransformMatrix(0.0f, 0.0f, 0.0f, viewRotation[0], viewRotation[1], viewRotation[2], &transformMatrix[0]);

                printf("pinch distance: %f\n", distance);
                update();
            }
        }
    }

    return QOpenGLWidget::event(event);
}

void OpenGLWidget::resizeGL(int w, int h){
    const qreal devicePixelRatioValue = devicePixelRatio();
    viewWidth = w * devicePixelRatioValue;
    viewHeight = h * devicePixelRatioValue;
    glViewport(0, 0, viewWidth, viewHeight);

    aspectScale = viewWidth/viewHeight;

    perspectiveMatrix[0] = fovScale / aspectScale;

#if 0
#else
    for (const GLuint& sharedRenderTexture : sharedRenderTextures) {
        glBindTexture(GL_TEXTURE_2D, sharedRenderTexture);
#if defined(__EMSCRIPTEN__)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, viewWidth, viewHeight, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
#else
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, viewWidth, viewHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
#endif
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glBindTexture(GL_TEXTURE_2D, customDepthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, viewWidth, viewHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, 0);
#endif

    //defaultShader.UseProgram();
//    defaultShader.ChangeUniform(1, &perspectiveMatrix[0], 16, GL_FALSE);
    //defaultShader.ChangeUniform(1, &transformMatrix[0], 16, GL_FALSE);
    //defaultShader.ChangeUniform(2, &perspectiveMatrix[0], 16, GL_FALSE);
    printf("resizeGL\n");

//    for(int i = 0; i < 4; i++){
//        printf("transformMatrix: %f %f %f %f\n", transformMatrix[i*4], transformMatrix[i*4+1], transformMatrix[i*4+2], transformMatrix[i*4+3]);
//    }

    for(int i = 0; i < 4; i++){
        printf("perspectiveMatrix: %f %f %f %f\n", perspectiveMatrix[i*4], perspectiveMatrix[i*4+1], perspectiveMatrix[i*4+2], perspectiveMatrix[i*4+3]);
    }

//    QMatrix4x4 viewMat(&transformMatrix[0]);
//    QMatrix4x4 perspectiveMat(&perspectiveMatrix[0]);
//    QMatrix4x4 transformMat = perspectiveMat * viewMat;

//    for(int i = 0; i < 3; i++){
//        QVector4D newPoint = transformMat.map(QVector4D(triangle[i*3],triangle[i*3+1],triangle[i*3+2],1.0f));
//        printf("newPoint: %f %f %f\n", newPoint.x(), newPoint.y(), newPoint.z());
//    }
}

void OpenGLWidget::dragEnterEvent(QDragEnterEvent* event){
    printf("drag enter event\n");
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void OpenGLWidget::dragMoveEvent(QDragMoveEvent* event) {
    printf("drag move event\n");

    event->acceptProposedAction();
}

void OpenGLWidget::dropEvent(QDropEvent* event){
    printf("drop Event\n");

    event->acceptProposedAction();

    const QMimeData* mimeData = event->mimeData();

    if (mimeData == nullptr || !mimeData->hasUrls())
        return;

    printf("has Urls\n");
    event->acceptProposedAction();
    const QList<QUrl> mimeDataUrls = mimeData->urls();
        
#if defined(__EMSCRIPTEN__)
    const QString localFileName = QString("/qt/tmp/%1").arg(mimeDataUrls.at(0).fileName());
#else
    const QString localFileName = mimeDataUrls.at(0).toLocalFile();
#endif
    // use localFileName.toUtf8().data() if debug project configuration crashes from localFileName.toStdString().c_str()
    printf("url: %s\n", localFileName.toStdString().c_str());
    QFile modelFile(localFileName);
    if (!modelFile.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    printf("file is open\n");

    std::vector<float> vertices;
    std::vector<float> textureCoordinates;
    std::vector<float> normals;

    std::vector<int> indices;
    std::vector<int> texturesIndices;
    std::vector<int> normalsIndices;

    QTextStream modelFileText(&modelFile);

    modelLoader.LoadModel(modelFileText);

    modelChanged = true;
    update();
}

void OpenGLWidget::wheelEvent(QWheelEvent* event){
    if(event->angleDelta().y() > 0){
        if(distance < 0.1f)
            return;

        distance -= 0.5f;
    }else{
        if(distance > 100.0f)
            return;

        distance += 0.5f;
    }

    calculateTransformMatrix(0.0f, 0.0f, 0.0f, viewRotation[0], viewRotation[1], viewRotation[2], &transformMatrix[0]);

    printf("distance: %f\n", distance);
    update();
    event->accept();
}

bool OpenGLWidget::raycast(float mousePosition[2], const float* const mins, const float* const maxs, float& distance) {
    const QMatrix4x4 perspectiveMat = QMatrix4x4(&perspectiveMatrix[0]);
    const QMatrix4x4 viewMat = QMatrix4x4(transformMatrix[0],transformMatrix[4],transformMatrix[8],transformMatrix[12],
                                            transformMatrix[1],transformMatrix[5],transformMatrix[9],transformMatrix[13],
                                            transformMatrix[2],transformMatrix[6],transformMatrix[10],transformMatrix[14],
                                            transformMatrix[3],transformMatrix[7],transformMatrix[11],transformMatrix[15]);
    const QMatrix4x4 invMatrix = QMatrix4x4(perspectiveMat * viewMat).inverted();
    const QVector4D mouseClickPosition(mousePosition[0], mousePosition[1], -1.0f, 1.0f);
    const QVector4D unprojectedMousePositionStartClip = invMatrix.map(mouseClickPosition);
    const QVector3D unprojectedMousePositionStartView(unprojectedMousePositionStartClip.x() / unprojectedMousePositionStartClip.w(),
        unprojectedMousePositionStartClip.y() / unprojectedMousePositionStartClip.w(),
        unprojectedMousePositionStartClip.z() / unprojectedMousePositionStartClip.w());
    const QVector4D unprojectedMousePositionEndClip = invMatrix.map(QVector4D(mousePosition[0], mousePosition[1], 1.0f, 1.0f));
    const QVector3D unprojectedMousePositionEndView(unprojectedMousePositionEndClip.x() / unprojectedMousePositionEndClip.w(),
        unprojectedMousePositionEndClip.y() / unprojectedMousePositionEndClip.w(),
        unprojectedMousePositionEndClip.z() / unprojectedMousePositionEndClip.w());

    const QVector3D origin = unprojectedMousePositionStartView;
    QVector3D direction(unprojectedMousePositionEndView.x() - unprojectedMousePositionStartView.x(),
        unprojectedMousePositionEndView.y() - unprojectedMousePositionStartView.y(),
        unprojectedMousePositionEndView.z() - unprojectedMousePositionStartView.z());

    const float invDirection[3] = { 1.0f / direction.x(), 1.0f / direction.y(), 1.0f / direction.z() };
    const float tx1 = (mins[0] - origin.x()) * invDirection[0];
    const float tx2 = (maxs[0] - origin.x()) * invDirection[0];

    float tmin = std::min(tx1, tx2);
    float tmax = std::max(tx1, tx2);

    const float ty1 = (mins[1] - origin.y()) * invDirection[1];
    const float ty2 = (maxs[1] - origin.y()) * invDirection[1];

    tmin = std::max(tmin, std::min(ty1, ty2));
    tmax = std::min(tmax, std::max(ty1, ty2));

    const float tz1 = (mins[2] - origin.z()) * invDirection[2];
    const float tz2 = (maxs[2] - origin.z()) * invDirection[2];

    tmin = std::max(tmin, std::min(tz1, tz2));
    tmax = std::min(tmax, std::max(tz1, tz2));

    if (tmax >= std::max(0.0f, tmin)) {
        //distance = tmin;
        return true;
    }

    return false;
}

bool OpenGLWidget::raycast(float mousePosition[2], const float triangle[9], const float triangleTextureCoordinates[6], QVector3D& outHitPoint, float& distance) {
//    printf("OpenGLWidget::raycast\n");

    const QMatrix4x4 perspectiveMat = QMatrix4x4(&perspectiveMatrix[0]);
//    const QMatrix4x4 perspectiveMat = QMatrix4x4(&perspectiveMatrix[0]);
//    const QMatrix4x4 viewMatrix = QMatrix4x4(&transformMatrix[0]);
    // const QMatrix4x4 viewMat = QMatrix4x4(&transformMatrix[0]);
    const QMatrix4x4 viewMat = QMatrix4x4(transformMatrix[0],transformMatrix[4],transformMatrix[8],transformMatrix[12],
                                            transformMatrix[1],transformMatrix[5],transformMatrix[9],transformMatrix[13],
                                            transformMatrix[2],transformMatrix[6],transformMatrix[10],transformMatrix[14],
                                            transformMatrix[3],transformMatrix[7],transformMatrix[11],transformMatrix[15]);
//    const QMatrix4x4 translateMat(&translate[0]);
//    const QMatrix4x4 rotateyMat(&rotationy[0]);
//    const QMatrix4x4 viewMatrix = translateMat*rotateyMat;
    const QMatrix4x4 invMatrix = QMatrix4x4(perspectiveMat*viewMat).inverted();
    const QVector4D mouseClickPosition(mousePosition[0], mousePosition[1], -1.0f, 1.0f);
    const QVector4D unprojectedMousePositionStartClip = invMatrix.map(mouseClickPosition);
//    printf("unprojectedMosuePositionStartClip: %f %f %f %f\n", mouseClickPosition.x(), mouseClickPosition.y(), mouseClickPosition.z(), mouseClickPosition.w());
//    printf("unprojectedMousePositionStartClip: %f %f %f %f\n", unprojectedMousePositionStartClip.x(), unprojectedMousePositionStartClip.y(), unprojectedMousePositionStartClip.z(), unprojectedMousePositionStartClip.w());
    const QVector3D unprojectedMousePositionStartView(unprojectedMousePositionStartClip.x()/unprojectedMousePositionStartClip.w(),
                                                        unprojectedMousePositionStartClip.y()/unprojectedMousePositionStartClip.w(),
                                                        unprojectedMousePositionStartClip.z()/unprojectedMousePositionStartClip.w());
//    printf("unprojectedMousePositionStart: %f %f %f\n", unprojectedMousePositionStartView.x(), unprojectedMousePositionStartView.y(), unprojectedMousePositionStartView.z());
    const QVector4D unprojectedMousePositionEndClip = invMatrix.map(QVector4D(mousePosition[0], mousePosition[1], 1.0f, 1.0f));
    const QVector3D unprojectedMousePositionEndView(unprojectedMousePositionEndClip.x()/unprojectedMousePositionEndClip.w(),
                                                      unprojectedMousePositionEndClip.y()/unprojectedMousePositionEndClip.w(),
                                                      unprojectedMousePositionEndClip.z()/unprojectedMousePositionEndClip.w());
//    printf("unprojectedMousePositionEnd: %f %f %f\n", unprojectedMousePositionEndView.x(), unprojectedMousePositionEndView.y(), unprojectedMousePositionEndView.z());

    const QVector3D origin = unprojectedMousePositionStartView;
//    printf("origin: %f %f %f\n", origin.x(), origin.y(), origin.z());
    QVector3D direction(unprojectedMousePositionEndView.x()-unprojectedMousePositionStartView.x(),
                              unprojectedMousePositionEndView.y()-unprojectedMousePositionStartView.y(),
                              unprojectedMousePositionEndView.z()-unprojectedMousePositionStartView.z());
    direction = direction.normalized();
//    printf("direction: %f %f %f\n", direction.x(), direction.y(), direction.z());

    const QVector3D edge1(triangle[3]-triangle[0], triangle[4]-triangle[1], triangle[5]-triangle[2]);
    const QVector3D edge2(triangle[6]-triangle[0], triangle[7]-triangle[1], triangle[8]-triangle[2]);

    const QVector3D P(QVector3D::crossProduct(direction, edge2));
    const float det(QVector3D::dotProduct(edge1, P));

    if(det == 0.0f){
        //printf("det == 0.0f\n");
        return false;
    }

    const float invDet = 1.0f / det;

    const QVector3D T(origin.x() - triangle[0], origin.y() - triangle[1], origin.z() - triangle[2]);
    const float u = QVector3D::dotProduct(T, P) * invDet;
    if(u < 0.0f || u > 1.0f){
        //printf("u outside\n");
        return false;
    }

    const QVector3D Q = QVector3D::crossProduct(T, edge1);
    const float v = QVector3D::dotProduct(direction, Q) * invDet;
    if(v < 0.0f || u + v > 1.0f){
        //printf("v and u+v outside\n");
        return false;
    }

    const float t = QVector3D::dotProduct(edge2, Q) * invDet;
    if(t < 0.0f){
        //printf("t behind\n");
        return false;
    }

    // hit point in world position
    const QVector3D worldHitPoint(origin[0] + t * direction[0],
                         origin[1] + t * direction[1],
                         origin[2] + t * direction[2]);
    //printf("worldHitPoint: %f %f %f\n", worldHitPoint.x(), worldHitPoint.y(), worldHitPoint.z());

    QVector3D originToWorldHitPoint(worldHitPoint.x()-origin.x(),
                                   worldHitPoint.y()-origin.y(),
                                   worldHitPoint.z()-origin.z());

    const float newDistance = sqrt(originToWorldHitPoint.x()*originToWorldHitPoint.x()+
                                   originToWorldHitPoint.y()*originToWorldHitPoint.y()+
                                   originToWorldHitPoint.z()*originToWorldHitPoint.z());

    if(newDistance > distance){
        return false;
    }

    distance = newDistance;

    // hit point in uv space
    outHitPoint = QVector3D(2.0f * ((1-u-v)*triangleTextureCoordinates[0]+triangleTextureCoordinates[2]*u+triangleTextureCoordinates[4]*v) - 1.0f,
                           2.0f * ((1-u-v)*triangleTextureCoordinates[1]+triangleTextureCoordinates[3]*u+triangleTextureCoordinates[5]*v) - 1.0f, 0.0f);

//    printf("outHitPoint: %f %f %f\n", outHitPoint.x(), outHitPoint.y(), outHitPoint.z());

    return true;
}

void OpenGLWidget::calculateTransformMatrix(const float x, const float y, const float z, const float rx, const float ry, const float rz, float* outTransformMatrix) {
    viewPosition[0] = 0.0f + distance * sinf(ry) * cosf(rx);
    viewPosition[1] = 0.0f + distance * sinf(rx);
    viewPosition[2] = 0.0f + distance * cosf(ry) * cosf(rx);

    QVector3D viewPos(viewPosition[0], viewPosition[1], viewPosition[2]);
    QVector3D forwardDirection(viewPosition[0], viewPosition[1], viewPosition[2]);
    forwardDirection.normalize();
    QVector3D worldUp(0.0f, 1.0f, 0.0f);
    QVector3D rightDirection(QVector3D::crossProduct(forwardDirection, worldUp));
    rightDirection.normalize();
    QVector3D upDirection(QVector3D::crossProduct(rightDirection, forwardDirection));
    upDirection.normalize();

    printf("viewPosition: %f %f %f\n", viewPosition[0], viewPosition[1], viewPosition[2]);

    // outTransformMatrix[0] = -rightDirection.x();
    // outTransformMatrix[1] = -rightDirection.y();
    // outTransformMatrix[2] = -rightDirection.z();
    // outTransformMatrix[3] = QVector3D::dotProduct(rightDirection, viewPos);
    // outTransformMatrix[4] = upDirection.x();
    // outTransformMatrix[5] = upDirection.y();
    // outTransformMatrix[6] = upDirection.z();
    // outTransformMatrix[7] = -QVector3D::dotProduct(upDirection, viewPos);
    // outTransformMatrix[8] = forwardDirection.x();
    // outTransformMatrix[9] = forwardDirection.y();
    // outTransformMatrix[10] = forwardDirection.z();
    // outTransformMatrix[11] = QVector3D::dotProduct(-forwardDirection, viewPos);
    // outTransformMatrix[12] = 0.0f;
    // outTransformMatrix[13] = 0.0f;
    // outTransformMatrix[14] = 0.0f;
    // outTransformMatrix[15] = 1.0f;

    // printf("rightDirection: %f %f %f\n", rightDirection.x(), rightDirection.y(), rightDirection.z());
    // printf("upDirection: %f %f %f\n", upDirection.x(), upDirection.y(), upDirection.z());
    // printf("forwardDirection: %f %f %f\n", forwardDirection.x(), forwardDirection.y(), forwardDirection.z());
    // printf("viewPos: %f %f %f\n", viewPos.x(),viewPos.y(),viewPos.z());
    // printf("newViewPos: %f\n", QVector3D::dotProduct(rightDirection, viewPos));
    // printf("newViewPos: %f\n", QVector3D::dotProduct(upDirection, viewPos));
    // printf("newViewPos: %f\n", QVector3D::dotProduct(-forwardDirection, viewPos));

    outTransformMatrix[0] = -rightDirection.x();
    outTransformMatrix[1] = upDirection.x();
    outTransformMatrix[2] = forwardDirection.x();
    outTransformMatrix[3] = 0.0f;
    outTransformMatrix[4] = -rightDirection.y();
    outTransformMatrix[5] = upDirection.y();
    outTransformMatrix[6] = forwardDirection.y();
    outTransformMatrix[7] = 0.0f;
    outTransformMatrix[8] = -rightDirection.z();
    outTransformMatrix[9] = upDirection.z();
    outTransformMatrix[10] = forwardDirection.z();
    outTransformMatrix[11] = 0.0f;
    outTransformMatrix[12] = -QVector3D::dotProduct(rightDirection, viewPos);
    outTransformMatrix[13] = -QVector3D::dotProduct(upDirection, viewPos);
    outTransformMatrix[14] = -QVector3D::dotProduct(forwardDirection, viewPos);
    outTransformMatrix[15] = 1.0f;
}
