//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Computação Gráfica e Visualização I
//               Prof. Eduardo Gastal
//
//     CÓDIGO BASE PARA O TRABALHO FINAL
//
// ---------------------------------------------------------------------------
// FONTE do código pronto utilizado neste arquivo e no restante do projeto:
//
//  - Este arquivo PARTE do código base da disciplina INF01047 (repositório
//    cgvis-base-trabalho-final, Prof. Eduardo Gastal, Instituto de
//    Informática da UFRGS) e dos laboratórios. Permanecem do original a
//    estrutura de inicialização de GLFW/GLAD, os callbacks de janela, as
//    funções ObjModel, BuildTrianglesAndAddToVirtualScene, ComputeNormals,
//    LoadShader, LoadTextureImage, PrintObjModelInfo e TextRendering_*.
//    Toda a lógica do jogo (cena, câmera, colisão, física, puzzle, sombras,
//    perspectiva forçada) foi escrita pela dupla nos demais arquivos de src/.
//
//  - FONTE das bibliotecas de terceiros, todas distribuídas junto ao código
//    base da disciplina:
//      GLFW 3.x        https://www.glfw.org/            licença zlib/libpng
//      GLAD 0.1.13a0   https://glad.dav1d.de/           domínio público / MIT
//      GLM 0.9.9       https://github.com/g-truc/glm    licença MIT
//      stb_image 2.15  http://nothings.org/stb_image.h  domínio público / MIT
//      tinyobjloader   https://github.com/tinyobjloader/tinyobjloader   MIT
//      freetype-gl     https://github.com/rougier/freetype-gl  BSD 2 cláusulas
//    Da GLM são usados apenas os TIPOS (vec3, vec4, mat4). Nenhuma função de
//    câmera ou de transformação da GLM é utilizada: matriz Model, View e
//    Projection saem de include/matrices.h, como exige o enunciado.
//
//  - FONTE dos modelos 3D e das texturas: ver data/FONTES.txt.
// ---------------------------------------------------------------------------

// Arquivos "headers" padrões de C podem ser incluídos em um
// programa C++, sendo necessário somente adicionar o caractere
// "c" antes de seu nome, e remover o sufixo ".h". Exemplo:
//    #include <stdio.h> // Em C
//  vira
//    #include <cstdio> // Em C++
//
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Headers abaixo são específicos de C++
#include <set>
#include <map>
#include <stack>
#include <string>
#include <vector>
#include <limits>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// Headers das bibliotecas OpenGL
#include <glad/glad.h>   // Criação de contexto OpenGL 3.3
#include <GLFW/glfw3.h>  // Criação de janelas do sistema operacional

// Headers da biblioteca GLM: criação de matrizes e vetores.
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

// Headers da biblioteca para carregar modelos obj
#include <tiny_obj_loader.h>

#include <stb_image.h>

// Headers locais, definidos na pasta "include/"
#include "utils.h"
#include "matrices.h"

// Modulos proprios do trabalho final
#include "scene.h"
#include "collisions.h"
#include "camera.h"
#include "player.h"
#include "grab.h"
#include "shadow.h"
#include "bezier.h"
#include "physics.h"
#include "level.h"

// Estrutura que representa um modelo geométrico carregado a partir de um
// arquivo ".obj". Veja https://en.wikipedia.org/wiki/Wavefront_.obj_file .
struct ObjModel
{
    tinyobj::attrib_t                 attrib;
    std::vector<tinyobj::shape_t>     shapes;
    std::vector<tinyobj::material_t>  materials;

    // Este construtor lê o modelo de um arquivo utilizando a biblioteca tinyobjloader.
    // Veja: https://github.com/syoyo/tinyobjloader
    ObjModel(const char* filename, const char* basepath = NULL, bool triangulate = true)
    {
        printf("Carregando objetos do arquivo \"%s\"...\n", filename);

        // Se basepath == NULL, então setamos basepath como o dirname do
        // filename, para que os arquivos MTL sejam corretamente carregados caso
        // estejam no mesmo diretório dos arquivos OBJ.
        std::string fullpath(filename);
        std::string dirname;
        if (basepath == NULL)
        {
            auto i = fullpath.find_last_of("/");
            if (i != std::string::npos)
            {
                dirname = fullpath.substr(0, i+1);
                basepath = dirname.c_str();
            }
        }

        std::string warn;
        std::string err;
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename, basepath, triangulate);

        if (!err.empty())
            fprintf(stderr, "\n%s\n", err.c_str());

        if (!ret)
            throw std::runtime_error("Erro ao carregar modelo.");

        for (size_t shape = 0; shape < shapes.size(); ++shape)
        {
            if (shapes[shape].name.empty())
            {
                fprintf(stderr,
                        "*********************************************\n"
                        "Erro: Objeto sem nome dentro do arquivo '%s'.\n"
                        "Veja https://www.inf.ufrgs.br/~eslgastal/fcg-faq-etc.html#Modelos-3D-no-formato-OBJ .\n"
                        "*********************************************\n",
                    filename);
                throw std::runtime_error("Objeto sem nome.");
            }
            printf("- Objeto '%s'\n", shapes[shape].name.c_str());
        }

        printf("OK.\n");
    }
};


// Declaração de funções utilizadas para pilha de matrizes de modelagem.
void PushMatrix(glm::mat4 M);
void PopMatrix(glm::mat4& M);

// Declaração de várias funções utilizadas em main().  Essas estão definidas
// logo após a definição de main() neste arquivo.
void BuildTrianglesAndAddToVirtualScene(ObjModel*); // Constrói representação de um ObjModel como malha de triângulos para renderização
void ComputeNormals(ObjModel* model); // Computa normais de um ObjModel, caso não existam.
void LoadShadersFromFiles(); // Carrega os shaders de vértice e fragmento, criando um programa de GPU
void LoadTextureImage(const char* filename); // Função que carrega imagens de textura
void DrawVirtualObject(const char* object_name); // Desenha um objeto armazenado em g_VirtualScene
void DrawInstance(const Instance& inst);           // Desenha uma instancia da cena (ver scene.h)
void DrawMeshGeometry(const char* object_name);    // So a geometria, sem uniforms de material (passo de profundidade)
std::vector<AABB> BuildSolidAABBs(std::vector<int>* out_instance_of_box = NULL); // AABBs solidas; opcionalmente, a instancia de cada caixa
glm::vec3 InstanceWorldCenter(int idx);            // Centro da AABB em mundo da instancia idx
GLuint LoadShader_Vertex(const char* filename);   // Carrega um vertex shader
GLuint LoadShader_Fragment(const char* filename); // Carrega um fragment shader
void LoadShader(const char* filename, GLuint shader_id); // Função utilizada pelas duas acima
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id); // Cria um programa de GPU
void PrintObjModelInfo(ObjModel*); // Função para debugging

// Declaração de funções auxiliares para renderizar texto dentro da janela
// OpenGL. Estas funções estão definidas no arquivo "textrendering.cpp".
void TextRendering_Init();
float TextRendering_LineHeight(GLFWwindow* window);
float TextRendering_CharWidth(GLFWwindow* window);
void TextRendering_PrintString(GLFWwindow* window, const std::string &str, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrix(GLFWwindow* window, glm::mat4 M, float x, float y, float scale = 1.0f);
void TextRendering_PrintVector(GLFWwindow* window, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProduct(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductMoreDigits(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductDivW(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);

// Funções abaixo renderizam como texto na janela OpenGL algumas matrizes e
// outras informações do programa. Definidas após main().
void TextRendering_ShowModelViewProjection(GLFWwindow* window, glm::mat4 projection, glm::mat4 view, glm::mat4 model, glm::vec4 p_model);
void TextRendering_ShowEulerAngles(GLFWwindow* window);
void TextRendering_ShowProjection(GLFWwindow* window);
void TextRendering_ShowFramesPerSecond(GLFWwindow* window);

// Funções callback para comunicação com o sistema operacional e interação do
// usuário. Veja mais comentários nas definições das mesmas, abaixo.
void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
void ErrorCallback(int error, const char* description);
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);

// Definimos uma estrutura que armazenará dados necessários para renderizar
// cada objeto da cena virtual.
struct SceneObject
{
    std::string  name;        // Nome do objeto
    size_t       first_index; // Índice do primeiro vértice dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    size_t       num_indices; // Número de índices do objeto dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    GLenum       rendering_mode; // Modo de rasterização (GL_TRIANGLES, GL_TRIANGLE_STRIP, etc.)
    GLuint       vertex_array_object_id; // ID do VAO onde estão armazenados os atributos do modelo
    glm::vec3    bbox_min; // Axis-Aligned Bounding Box do objeto
    glm::vec3    bbox_max;
};

// Abaixo definimos variáveis globais utilizadas em várias funções do código.

// A cena virtual é uma lista de objetos nomeados, guardados em um dicionário
// (map).  Veja dentro da função BuildTrianglesAndAddToVirtualScene() como que são incluídos
// objetos dentro da variável g_VirtualScene, e veja na função main() como
// estes são acessados.
std::map<std::string, SceneObject> g_VirtualScene;

// Pilha que guardará as matrizes de modelagem.
std::stack<glm::mat4>  g_MatrixStack;

// Razão de proporção da janela (largura/altura). Veja função FramebufferSizeCallback().
float g_ScreenRatio = 1.0f;

// "g_LeftMouseButtonPressed = true" se o usuário está com o botão esquerdo do mouse
// pressionado no momento atual. Veja função MouseButtonCallback().
bool g_LeftMouseButtonPressed = false;
bool g_RightMouseButtonPressed = false; // Análogo para botão direito do mouse
bool g_MiddleMouseButtonPressed = false; // Análogo para botão do meio do mouse

// Estado da camera (1a pessoa + look-at) e do jogador (M1 - Andar).
Camera      g_Camera;
Player      g_Player;

// Estado da mecanica de perspectiva forcada (M2). Ver grab.h.
GrabState   g_Grab;

// Estado da animacao por curva de Bezier cubica (M3). Ver bezier.h.
BezierState g_Bezier;

// Teclas Q e E: giram o objeto que esta na mao.
bool        g_RotateObjLeft  = false;
bool        g_RotateObjRight = false;

// Pedidos pendentes de alternancia/troca de alvo da camera look-at (teclas C e V).
bool        g_ToggleCameraRequest = false;
bool        g_CycleLookAtRequest  = false;

// Clique pendente de tratamento. O picking precisa da lista de AABBs da cena,
// que so existe dentro do laco principal, entao o callback apenas registra o
// pedido e a posicao do cursor em NDC; quem resolve e o laco.
bool        g_GrabRequest = false;

// Largada pendente (M6). Com GrabConfig::HOLD_TO_CARRY, soltar o botao do
// mouse pede para largar o objeto. Se ele nao couber onde esta (SEM ESPACO),
// o pedido fica pendente e e tentado de novo a cada quadro, ate caber.
bool        g_GrabDropPending = false;

// Estado do puzzle da fase (M6): botoes, porta e vitoria. Ver level.h.
LevelState  g_Level;
bool        g_RestartRequest = false;   // tecla N

// Troca de fase (M9). Ao vencer a fase 1, a cena inteira e reconstruida para a
// fase 2 e o cronometro continua de onde parou; so o tempo TOTAL conta no
// fim. Ver LoadPhase() e o laco principal.
float       g_PhaseDelay = 0.0f;        // segundos restantes mostrando "fase concluida"
double      g_GrabNdcX    = 0.0;
double      g_GrabNdcY    = 0.0;
PlayerInput g_PlayerInput = { false, false, false, false, false };
bool        g_CursorLocked = true;
bool        g_FirstMouse   = true;

// Variável que controla o tipo de projeção utilizada: perspectiva ou ortográfica.
bool g_UsePerspectiveProjection = true;

// Variável que controla se o texto informativo será mostrado na tela.
bool g_ShowInfoText = true;

// Variáveis que definem um programa de GPU (shaders). Veja função LoadShadersFromFiles().
GLuint g_GpuProgramID = 0;
GLint g_model_uniform;
GLint g_view_uniform;
GLint g_projection_uniform;
GLint g_bbox_min_uniform;
GLint g_bbox_max_uniform;

// Uniforms do material da instancia (ver scene.h e shader_fragment.glsl)
GLint g_uv_mode_uniform;
GLint g_uv_scale_uniform;
GLint g_tex_id_uniform;
GLint g_ks_uniform;
GLint g_shininess_uniform;

// Uniforms de iluminacao
GLint g_pattern_uniform;
GLint g_emissive_uniform;
GLint g_shading_mode_uniform;

GLint g_light1_pos_uniform;
GLint g_light1_color_uniform;
GLint g_light2_pos_uniform;
GLint g_light2_color_uniform;
GLint g_light2_dir_uniform;
GLint g_light2_cos_outer_uniform;
GLint g_light2_cos_inner_uniform;
GLint g_ambient_sky_uniform;
GLint g_ambient_ground_uniform;
GLint g_camera_position_uniform;

// Uniforms do shadow mapping no shader principal
GLint g_shadow_far_uniform;
GLint g_shadow_enabled_uniform;

// Programa de GPU e uniforms do passo de profundidade (shader_shadow_*.glsl)
GLuint g_ShadowProgramID = 0;
GLint  g_shadow_model_uniform;
GLint  g_shadow_face_uniform;
GLint  g_shadow_lightpos_uniform;
GLint  g_shadow_far_range_uniform;

// Mapa de sombra e a tecla que o liga e desliga (util na apresentacao, para
// mostrar a diferenca que a sombra faz na percepcao de tamanho).
// Uma sombra onidirecional por luminaria.
PointShadow g_Shadow1;   // faixa curta no centro do teto
PointShadow g_Shadow2;   // pendente em cone na quina
bool      g_ShadowEnabled = true;

// Tempo decorrido desde o quadro anterior, em segundos. TODA movimentacao do
// jogo deve ser multiplicada por esta variavel, para que a velocidade nao
// dependa da maquina. Requisito de "animacao baseada no tempo" do enunciado.
float g_DeltaTime = 0.0f;

// Passo fixo da fisica dos objetos (M8). Tempo de jogo que ainda nao foi
// simulado pelos objetos soltos: cada quadro soma g_DeltaTime aqui e consome
// em fatias de PhysicsConfig::FIXED_STEP (ver o laco principal). Sempre fica
// em [0, FIXED_STEP) entre um quadro e outro. Zerado no reinicio (tecla N).
float g_PhysicsAccumulator = 0.0f;

// Número de texturas carregadas pela função LoadTextureImage()
GLuint g_NumLoadedTextures = 0;

// ---------------------------------------------------------------------------
// Carrega uma fase (M9): reconstroi a cena inteira, reposiciona as duas luzes
// (e os cube maps de sombra), reinicia a curva de Bezier, a logica da fase, a
// mecanica de pegar, o jogador e a camera.
//
// "carried" e o tempo somado das fases ja concluidas: o cronometro de uma fase
// nova comeca em zero, mas o TOTAL mostrado no fim soma as duas.
//
// As malhas (g_VirtualScene) e as texturas da GPU NAO sao recarregadas: as
// duas fases usam o mesmo acervo, so com instancias diferentes.
// ---------------------------------------------------------------------------
void LoadPhase(int phase, float carried)
{
    BuildScene(g_Instances, phase);

    // As luminarias mudam de lugar de uma fase para a outra (scene.cpp), e a
    // posicao da luz tem de ser a MESMA no shader e no cube map de sombra.
    g_Shadow1.position = (g_LampP0 + g_LampP1) * 0.5f;
    g_Shadow2.position = g_Lamp2Pos;

    BezierInit(g_Bezier, g_BezierInstance);
    g_Camera.lookat_instance = g_BezierInstance;

    LevelInit(g_Level, phase, carried);

    GrabInit(g_Grab);
    g_GrabDropPending = false;

    PlayerInit(g_Player, ScenePlayerSpawn(phase));
    CameraInit(g_Camera, PlayerEyePosition(g_Player), 0.0f, 0.0f);
    g_Camera.lookat_instance = g_BezierInstance;

    // Tempo de fisica que sobrou da fase anterior nao vale para a nova: sem
    // isto, os objetos recem-posicionados dariam um passo a mais no primeiro
    // quadro.
    g_PhysicsAccumulator = 0.0f;
    g_PhaseDelay         = 0.0f;
}

int main(int argc, char* argv[])
{
    // Inicializamos a biblioteca GLFW, utilizada para criar uma janela do
    // sistema operacional, onde poderemos renderizar com OpenGL.
    int success = glfwInit();
    if (!success)
    {
        fprintf(stderr, "ERROR: glfwInit() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos o callback para impressão de erros da GLFW no terminal
    glfwSetErrorCallback(ErrorCallback);

    // Pedimos para utilizar OpenGL versão 3.3 (ou superior)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    // Pedimos para utilizar o perfil "core", isto é, utilizaremos somente as
    // funções modernas de OpenGL.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Criamos uma janela do sistema operacional, com 800 colunas e 600 linhas
    // de pixels, e com título "INF01047 ...".
    GLFWwindow* window;
    window = glfwCreateWindow(800, 600, "INF01047 - Infraliminal", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        fprintf(stderr, "ERROR: glfwCreateWindow() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos a função de callback que será chamada sempre que o usuário
    // pressionar alguma tecla do teclado ...
    glfwSetKeyCallback(window, KeyCallback);
    // ... ou clicar os botões do mouse ...
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    // ... ou movimentar o cursor do mouse em cima da janela ...
    glfwSetCursorPosCallback(window, CursorPosCallback);
    // ... ou rolar a "rodinha" do mouse.
    glfwSetScrollCallback(window, ScrollCallback);

    // Capturamos o cursor do mouse para controle continuo da camera em 1a
    // pessoa (pode ser liberado/reativado com TAB).
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Indicamos que as chamadas OpenGL deverão renderizar nesta janela
    glfwMakeContextCurrent(window);

    // Carregamento de todas funções definidas por OpenGL 3.3, utilizando a
    // biblioteca GLAD.
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);

    // Definimos a função de callback que será chamada sempre que a janela for
    // redimensionada, por consequência alterando o tamanho do "framebuffer"
    // (região de memória onde são armazenados os pixels da imagem).
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    FramebufferSizeCallback(window, 800, 600); // Forçamos a chamada do callback acima, para definir g_ScreenRatio.

    // Imprimimos no terminal informações sobre a GPU do sistema
    const GLubyte *vendor      = glGetString(GL_VENDOR);
    const GLubyte *renderer    = glGetString(GL_RENDERER);
    const GLubyte *glversion   = glGetString(GL_VERSION);
    const GLubyte *glslversion = glGetString(GL_SHADING_LANGUAGE_VERSION);

    printf("GPU: %s, %s, OpenGL %s, GLSL %s\n", vendor, renderer, glversion, glslversion);

    // Carregamos os shaders de vértices e de fragmentos que serão utilizados
    // para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
    //
    LoadShadersFromFiles();

    // Carregamos cinco imagens para serem utilizadas como textura (M5: >= 3 imagens)
    LoadTextureImage("../../data/red_brick_diff_1k.jpg");        // TextureImage0
    LoadTextureImage("../../data/rocky_terrain_02_diff_1k.jpg"); // TextureImage1
    LoadTextureImage("../../data/die_diff.jpg");                 // TextureImage2 (atlas 6 faces do dado)
    LoadTextureImage("../../data/rubik_diff.jpg");               // TextureImage3 (atlas 6 faces do cubo magico)
    LoadTextureImage("../../data/pawn_wood_diff.jpg");           // TextureImage4 (madeira torneada do peao)
    LoadTextureImage("../../data/mario_diff.jpg");               // TextureImage5 (atlas da fotogrametria do boneco)

    // Construímos a representação de objetos geométricos através de malhas de triângulos
    ObjModel spheremodel("../../data/sphere.obj");
    ComputeNormals(&spheremodel);
    BuildTrianglesAndAddToVirtualScene(&spheremodel);

    ObjModel bunnymodel("../../data/bunny.obj");
    ComputeNormals(&bunnymodel);
    BuildTrianglesAndAddToVirtualScene(&bunnymodel);

    ObjModel planemodel("../../data/plane.obj");
    ComputeNormals(&planemodel);
    BuildTrianglesAndAddToVirtualScene(&planemodel);

    // Cubo unitario criado por nos. E a base de toda a geometria da fase:
    // piso, teto, paredes e caixas sao instancias desta mesma malha.
    ObjModel cubemodel("../../data/cube.obj");
    ComputeNormals(&cubemodel);
    BuildTrianglesAndAddToVirtualScene(&cubemodel);

    // Cone gerado por revolucao, usado como luminaria pendente.
    ObjModel conemodel("../../data/cone.obj");
    ComputeNormals(&conemodel);
    BuildTrianglesAndAddToVirtualScene(&conemodel);

    // Malhas do marco M5 (Assets e luz): peao por revolucao, dado chanfrado e cubo magico.
    ObjModel pawnmodel("../../data/pawn.obj");
    ComputeNormals(&pawnmodel);
    BuildTrianglesAndAddToVirtualScene(&pawnmodel);

    ObjModel diemodel("../../data/die.obj");
    ComputeNormals(&diemodel);
    BuildTrianglesAndAddToVirtualScene(&diemodel);

    ObjModel rubikmodel("../../data/rubik.obj");
    ComputeNormals(&rubikmodel);
    BuildTrianglesAndAddToVirtualScene(&rubikmodel);

    // Boneco reconstruido por fotogrametria (M10), o unico asset da cena que
    // vem de digitalizacao e nao de modelagem procedural. A malha ja chega
    // centrada na origem e com altura 1, como as demais.
    ObjModel mariomodel("../../data/mario.obj");
    ComputeNormals(&mariomodel);
    BuildTrianglesAndAddToVirtualScene(&mariomodel);

    // Monta a lista de instancias da fase 1 (ver scene.cpp). E preciso ter a
    // cena montada antes das sombras, para saber onde estao as luminarias.
    BuildScene(g_Instances, Phase::ONE);

    // Sombras onidirecionais, uma por luminaria. Cada uma grava, em seis
    // faces de 90 graus, a distancia ate a primeira superficie em todas as
    // direcoes ao redor da luz. Os cube maps sao criados uma unica vez; ao
    // trocar de fase, so a posicao da luz muda (LoadPhase).
    {
        glm::vec3 lamp1 = (g_LampP0 + g_LampP1) * 0.5f;

        bool ok1 = PointShadowInit(g_Shadow1, ShadowConfig::RESOLUTION,
                                   ShadowConfig::TEXTURE_UNIT_1,
                                   lamp1, ShadowConfig::FAR_RANGE);
        bool ok2 = PointShadowInit(g_Shadow2, ShadowConfig::RESOLUTION,
                                   ShadowConfig::TEXTURE_UNIT_2,
                                   g_Lamp2Pos, ShadowConfig::FAR_RANGE);

        printf("Shadow cube maps: %dx%d por face; luz 1 %s, luz 2 %s.\n",
               ShadowConfig::RESOLUTION, ShadowConfig::RESOLUTION,
               ok1 ? "ok" : "falhou", ok2 ? "ok" : "falhou");
    }

    // Inicializa a fase 1 inteira: cena, luzes, curva de Bezier cubica (M3),
    // logica do puzzle (M6), mecanica de pegar (M2), jogador e camera em
    // primeira pessoa. O jogador nasce perto da parede -X olhando para +X
    // (yaw = 0), em direcao aos objetos e ao vao da saida elevada.
    LoadPhase(Phase::ONE, 0.0f);

    {
        std::vector<AABB> boxes = BuildSolidAABBs();
        printf("Cena: %d instancias, %d AABBs solidas.\n",
               (int)g_Instances.size(), (int)boxes.size());
    }

    if ( argc > 1 )
    {
        ObjModel model(argv[1]);
        BuildTrianglesAndAddToVirtualScene(&model);
    }

    // Inicializamos o código para renderização de texto.
    TextRendering_Init();

    // Habilitamos o Z-buffer. Veja slides 104-116 do documento Aula_09_Projecoes.pdf.
    glEnable(GL_DEPTH_TEST);

    // Habilitamos o Backface Culling. Veja slides 8-13 do documento Aula_02_Fundamentos_Matematicos.pdf, slides 23-34 do documento Aula_13_Clipping_and_Culling.pdf e slides 112-123 do documento Aula_14_Laboratorio_3_Revisao.pdf.
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Ficamos em um loop infinito, renderizando, até que o usuário feche a janela
    while (!glfwWindowShouldClose(window))
    {
        // Aqui executamos as operações de renderização

        // Definimos a cor do "fundo" do framebuffer como branco.  Tal cor é
        // definida como coeficientes RGBA: Red, Green, Blue, Alpha; isto é:
        // Vermelho, Verde, Azul, Alpha (valor de transparência).
        // Conversaremos sobre sistemas de cores nas aulas de Modelos de Iluminação.
        //
        //           R     G     B     A
        glClearColor(0.9f, 0.9f, 1.0f, 1.0f);

        // "Pintamos" todos os pixels do framebuffer com a cor definida acima,
        // e também resetamos todos os pixels do Z-buffer (depth buffer).
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Pedimos para a GPU utilizar o programa de GPU criado acima (contendo
        // os shaders de vértice e fragmentos).
        glUseProgram(g_GpuProgramID);

        // ------------------------------------------------------------------
        // Delta time: tempo decorrido desde o quadro anterior.
        // Toda movimentacao do jogo e multiplicada por ele, para que a
        // velocidade seja a mesma em qualquer maquina.
        // ------------------------------------------------------------------
        static double prev_time = glfwGetTime();
        double now_time = glfwGetTime();
        g_DeltaTime = (float)(now_time - prev_time);
        prev_time = now_time;

        // Travamos o passo maximo. Sem isto, um engasgo do sistema produziria
        // um quadro muito longo e os objetos atravessariam a geometria.
        if (g_DeltaTime > 0.1f)
            g_DeltaTime = 0.1f;

        // ------------------------------------------------------------------
        // Reinicio da fase (tecla N, M6): cena, jogador e camera voltam ao
        // estado inicial.
        // ------------------------------------------------------------------
        if (g_RestartRequest)
        {
            g_RestartRequest  = false;
            g_GrabDropPending = false;

            if (g_Level.game_won)
            {
                // Jogo terminado: N comeca de novo da fase 1, com o tempo
                // total zerado.
                LoadPhase(Phase::ONE, 0.0f);
            }
            else
            {
                // Durante o jogo, N reinicia a FASE ATUAL: o tempo dela volta
                // a zero e o das fases ja concluidas continua valendo.
                LevelRestart(g_Level);
                GrabInit(g_Grab);
                BezierInit(g_Bezier, g_BezierInstance);
                PlayerInit(g_Player, ScenePlayerSpawn(g_Level.phase));
                CameraInit(g_Camera, PlayerEyePosition(g_Player), 0.0f, 0.0f);
                g_Camera.lookat_instance = g_BezierInstance;

                // Tempo de fisica que sobrou da fase anterior nao vale para a
                // nova: sem isto, os objetos recem-reposicionados dariam um
                // passo a mais (ou a menos) logo no primeiro quadro.
                g_PhysicsAccumulator = 0.0f;
                g_PhaseDelay         = 0.0f;
            }
        }

        // ------------------------------------------------------------------
        // Animacao por curva de Bezier cubica (M3), baseada em g_DeltaTime.
        // ------------------------------------------------------------------
        BezierUpdate(g_Bezier, g_DeltaTime);

        // ------------------------------------------------------------------
        // Alternancia entre camera em 1a pessoa e camera look-at (tecla C) e
        // troca de objeto observado pela look-at (tecla V).
        // Se o jogador estiver carregando um objeto, a camera look-at foca
        // nele por padrao (PLANO.md); caso contrario, aponta para o objeto
        // na curva de Bezier ou para os objetos interativos da sala.
        // ------------------------------------------------------------------
        if (g_ToggleCameraRequest)
        {
            g_ToggleCameraRequest = false;

            if (g_Camera.mode == CAM_FIRST_PERSON)
            {
                int target_idx = g_Camera.lookat_instance;
                if (GrabIsHolding(g_Grab))
                    target_idx = g_Grab.instance;
                else if (target_idx < 0 || target_idx >= (int)g_Instances.size())
                    target_idx = (g_BezierInstance >= 0) ? g_BezierInstance : 0;

                CameraEnterLookAt(g_Camera, target_idx, InstanceWorldCenter(target_idx));
            }
            else
            {
                g_Camera.mode = CAM_FIRST_PERSON;
                g_Camera.eye  = PlayerEyePosition(g_Player);
            }
        }

        if (g_CycleLookAtRequest)
        {
            g_CycleLookAtRequest = false;

            std::vector<int> candidates;
            if (g_BezierInstance >= 0 && g_BezierInstance < (int)g_Instances.size())
                candidates.push_back(g_BezierInstance);
            for (int i = 0; i < (int)g_Instances.size(); ++i)
            {
                if (g_Instances[i].grabbable && i != g_BezierInstance)
                    candidates.push_back(i);
            }

            if (!candidates.empty())
            {
                int next_idx = candidates[0];
                for (size_t k = 0; k < candidates.size(); ++k)
                {
                    if (candidates[k] == g_Camera.lookat_instance)
                    {
                        next_idx = candidates[(k + 1) % candidates.size()];
                        break;
                    }
                }
                CameraEnterLookAt(g_Camera, next_idx, InstanceWorldCenter(next_idx));
            }
        }

        // ------------------------------------------------------------------
        // Fisica do jogador e atualizacao da camera (M1 - Andar / M3 - Look-At).
        // As AABBs solidas sao recalculadas a cada quadro e passadas para
        // UpdatePlayer, que aplica gravidade por Euler semi-implicito e
        // resolve colisoes jogador x cena eixo por eixo em collisions.cpp.
        // ------------------------------------------------------------------
        std::vector<int>  box_instance;
        std::vector<AABB> solid_boxes = BuildSolidAABBs(&box_instance);
        if (g_Camera.mode == CAM_FIRST_PERSON)
        {
            UpdatePlayer(g_Player, g_PlayerInput, g_Camera.yaw,
                         solid_boxes, g_DeltaTime);

            // Caiu para fora da sala (pela saida): volta ao ponto inicial.
            if (g_Player.pos.y < LevelConfig::KILL_Y)
                PlayerInit(g_Player, glm::vec3(-4.6f, 0.0f, 0.0f));

            g_Camera.eye = PlayerEyePosition(g_Player);
        }
        else
        {
            glm::vec3 target_pos = InstanceWorldCenter(g_Camera.lookat_instance);
            CameraUpdateLookAt(g_Camera, target_pos,
                               g_PlayerInput.left, g_PlayerInput.right,
                               g_PlayerInput.forward, g_PlayerInput.backward,
                               g_DeltaTime);
        }

        // Clique pendente: pega o objeto sob o cursor, ou solta o que esta na
        // mao. Tratado aqui porque depende das AABBs deste quadro.
        //
        // Com HOLD_TO_CARRY (M6), apertar pega e soltar o botao larga; sem,
        // cada clique alterna entre pegar e soltar, como no M2.
        if (g_GrabRequest)
        {
            g_GrabRequest = false;

            if (!GrabIsHolding(g_Grab))
            {
                // Um pedido de largar que sobrou de antes nao vale para o
                // objeto que esta sendo pego agora.
                g_GrabDropPending = false;
                bool picked = GrabTryPick(g_Grab, g_Camera, g_ScreenRatio,
                                          (float)g_GrabNdcX, (float)g_GrabNdcY,
                                          solid_boxes, box_instance);

                // Clique rapido: o botao ja foi solto antes deste quadro.
                if (picked && GrabConfig::HOLD_TO_CARRY && !g_LeftMouseButtonPressed)
                    g_GrabDropPending = true;

                // Nada pegavel sob a mira: se o clique acertou a esfera da
                // curva de Bezier (teste raio x esfera, collisions.cpp), a
                // camera look-at passa a segui-la. A esfera nao e solida e
                // nao esta na lista de AABBs, por isso o teste separado; e
                // uma parede na frente dela continua tendo prioridade.
                if (!picked && g_BezierInstance >= 0 &&
                    g_BezierInstance < (int)g_Instances.size())
                {
                    glm::vec3 origin, dir;
                    BuildCursorRay(g_Camera, g_ScreenRatio,
                                   (float)g_GrabNdcX, (float)g_GrabNdcY,
                                   &origin, &dir);

                    const Instance& sph = g_Instances[g_BezierInstance];
                    glm::vec3 center = InstanceWorldCenter(g_BezierInstance);
                    float     radius = sph.scale.x;   // sphere.obj tem raio 1

                    float t_sphere = 0.0f;
                    if (RaySphere(origin, dir, center, radius, &t_sphere))
                    {
                        RayHit wall = RaycastBoxes(origin, dir, solid_boxes, -1);
                        if (!wall.hit || t_sphere < wall.t)
                            CameraEnterLookAt(g_Camera, g_BezierInstance, center);
                    }
                }
            }
            else if (!GrabConfig::HOLD_TO_CARRY)
            {
                g_GrabDropPending = true;
            }
            else
            {
                // Largada estava pendente (sem espaco) e o jogador apertou de
                // novo: ele quer continuar carregando.
                g_GrabDropPending = false;
            }
        }

        // ------------------------------------------------------------------
        // Mecanica de perspectiva forcada (M2).
        //
        // Rotacao do objeto na mao (Q e E) e, em seguida, recalculo da sua
        // posicao e escala ANTES de processar eventual largada pendente, para
        // que o objeto seja testado e solto na posicao ja atualizada deste
        // quadro. Ambas multiplicadas por g_DeltaTime.
        // ------------------------------------------------------------------
        if (GrabIsHolding(g_Grab))
        {
            float spin = 0.0f;
            if (g_RotateObjLeft)  spin += 1.0f;
            if (g_RotateObjRight) spin -= 1.0f;

            if (spin != 0.0f)
                GrabRotate(g_Grab, spin * GrabConfig::ROTATE_SPEED * g_DeltaTime);
        }

        if (g_Camera.mode == CAM_FIRST_PERSON)
        {
            // g_DeltaTime (M8): GrabUpdate mede quanto o centro do objeto
            // andou neste quadro, v = (c_agora - c_antes) / dt, e e com essa
            // velocidade que ele sai da mao ao ser solto (ver grab.h).
            GrabUpdate(g_Grab, g_Camera, solid_boxes, box_instance,
                       PlayerAABB(g_Player), g_DeltaTime);
        }

        if (g_GrabDropPending)
        {
            if (!GrabIsHolding(g_Grab))
                g_GrabDropPending = false;
            else if (GrabTryRelease(g_Grab, g_Camera, solid_boxes, box_instance,
                                    PlayerAABB(g_Player)))
                g_GrabDropPending = false;
        }

        // ------------------------------------------------------------------
        // Gravidade dos objetos soltos (M6) com PASSO FIXO (M8).
        //
        // Depois do pegar/soltar deste quadro: um objeto largado agora ja
        // comeca a cair, e o botao enxerga as posicoes atualizadas.
        //
        // Ate o M7 a fisica dos objetos andava um passo por quadro com o
        // proprio g_DeltaTime. Agora ela anda em passos de tamanho CONSTANTE
        // h = PhysicsConfig::FIXED_STEP (1/240 s), com um acumulador:
        //
        //     acc <- acc + dt_quadro
        //     enquanto acc >= h:   simula h;   acc <- acc - h
        //
        // O que sobra em acc (menos que h) fica para o quadro seguinte, entao
        // em media a fisica avanca exatamente o tempo real decorrido. A 60
        // quadros por segundo isso da 4 passos por quadro; a 240, 1 passo.
        //
        // Por que so os objetos usam passo fixo:
        //   - Os objetos sao os que EMPILHAM, TOMBAM e ROLAM. O tombo integra
        //     um pendulo (alpha = torque/I) por Euler, o rolamento integra
        //     atrito e quique, e o sono depende de limiares de velocidade:
        //     com dt variavel o mesmo arremesso terminaria em lugares
        //     diferentes a 30 e a 144 quadros por segundo. Com h constante o
        //     resultado nao depende da maquina.
        //   - h pequeno limita o quanto o objeto anda e GIRA por passo. A
        //     translacao ja e testada por varredura (collisions.cpp), mas a
        //     ROTACAO de tombar/rolar so e testada na pose final do passo
        //     (tip.cpp desfaz o giro se a caixa nova entra em algo); com
        //     h = 1/240 s, a 20 m/s (MAX_FALL_SPEED) o objeto anda 8,3 cm por
        //     passo, menos que os 20 cm de uma parede, e a 10 rad/s gira so
        //     0,04 rad.
        //   - O jogador continua por quadro: o movimento dele e cinematico
        //     (velocidade de caminhada constante, pulo), a colisao dele ja e
        //     resolvida eixo a eixo por varredura com dt limitado a 0,1 s, e
        //     a camera, que esta presa aos olhos dele, PRECISA andar todo
        //     quadro (se andasse em passos de fisica, a imagem avancaria 1 ou
        //     2 passos alternadamente e tremeria). Pelo mesmo motivo o objeto
        //     na mao (GrabUpdate, preso ao raio da camera) e a porta/botao
        //     (LevelUpdate, porta com velocidade constante) ficam por quadro.
        //
        // Durante os sub-passos o jogador fica parado na posicao deste
        // quadro: a caixa dele entra como obstaculo constante.
        //
        // Teto de MAX_SUBSTEPS por quadro (24 * 1/240 s = 0,1 s, o mesmo
        // limite de g_DeltaTime). Se a maquina nao der conta, o que sobrar e
        // DESCARTADO em vez de acumulado: acumular faria o proximo quadro
        // simular ainda mais passos, ficar ainda mais lento, e assim por
        // diante (a "espiral da morte"). Descartando, o jogo so fica em
        // camera lenta enquanto a maquina estiver sobrecarregada. Com os
        // valores atuais o limite de 0,1 s de g_DeltaTime ja segura quase
        // tudo; o teto protege o caso de alguem diminuir FIXED_STEP sem
        // aumentar MAX_SUBSTEPS (test/t_b1.cpp, C2).
        // ------------------------------------------------------------------
        {
            const float h = PhysicsConfig::FIXED_STEP;
            AABB player_box = PlayerAABB(g_Player);

            g_PhysicsAccumulator += g_DeltaTime;

            int substeps = 0;
            while (g_PhysicsAccumulator >= h && substeps < PhysicsConfig::MAX_SUBSTEPS)
            {
                UpdateFallingObjects(g_Grab.instance, player_box, h);
                g_PhysicsAccumulator -= h;
                ++substeps;
            }

            // Bateu no teto e ainda sobrou pelo menos um passo inteiro:
            // descarta (ver acima).
            if (g_PhysicsAccumulator >= h)
                g_PhysicsAccumulator = 0.0f;
        }

        // Logica da fase (M6), por quadro: os botoes enxergam as posicoes dos
        // objetos depois de todos os sub-passos deste quadro.
        LevelUpdate(g_Level, g_Grab.instance, PlayerAABB(g_Player), g_DeltaTime);

        // ------------------------------------------------------------------
        // Troca de fase (M9). Vencer uma fase que nao e a ultima segura a
        // tela por PHASE_HOLD segundos (o jogador le o aviso no corredor da
        // saida) e entao carrega a proxima, levando o tempo ja gasto para o
        // total.
        // ------------------------------------------------------------------
        if (g_Level.won && !g_Level.game_won)
        {
            const float PHASE_HOLD = 2.5f;

            if (g_PhaseDelay <= 0.0f)
                g_PhaseDelay = PHASE_HOLD;

            g_PhaseDelay -= g_DeltaTime;

            if (g_PhaseDelay <= 0.0f)
                LoadPhase(g_Level.phase + 1, g_Level.carried + g_Level.win_time);
        }

        glm::vec4 camera_position_c = CameraEyePosition(g_Camera);
        glm::mat4 view              = CameraViewMatrix(g_Camera);
        glm::mat4 projection        = CameraProjectionMatrix(
            g_Camera, g_ScreenRatio, g_UsePerspectiveProjection);

        // ------------------------------------------------------------------
        // Passo 1 do shadow mapping: renderiza a cena do ponto de vista da
        // luz, gravando apenas profundidade no framebuffer do mapa.
        //
        // Tem que acontecer DEPOIS de toda a logica do quadro (Bezier, objeto
        // carregado, jogador). Se fosse antes, o mapa ficaria um quadro
        // atrasado e a sombra escorregaria visivelmente atras do objeto em
        // movimento.
        // ------------------------------------------------------------------
        // ------------------------------------------------------------------
        // Passo de profundidade: para cada luminaria, seis renderizacoes de
        // 90 graus (uma por face do cube map), gravando a distancia ate a
        // primeira superficie.
        //
        // Custa pouco: so os objetos da fase projetam sombra, e sao poucos.
        // ------------------------------------------------------------------
        int fb_w = 0, fb_h = 0;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);

        if (g_ShadowEnabled)
        {
            glUseProgram(g_ShadowProgramID);

            // Sem descarte de faces no passo de profundidade.
            //
            // Com backface culling, um objeto que ENVOLVE a luz nao projetaria
            // sombra nenhuma: de dentro dele so se enxergam as faces de tras,
            // que seriam descartadas. Como a mecanica do jogo permite crescer
            // um objeto em cima da luminaria, esse caso acontece. Desenhando
            // os dois lados, a face mais proxima sempre fica gravada.
            glDisable(GL_CULL_FACE);

            const PointShadow* lights[2] = { &g_Shadow1, &g_Shadow2 };

            for (int k = 0; k < 2; ++k)
            {
                const PointShadow& sm = *lights[k];
                if (!sm.ready)
                    continue;

                glUniform3f(g_shadow_lightpos_uniform,
                            sm.position.x, sm.position.y, sm.position.z);
                glUniform1f(g_shadow_far_range_uniform, sm.far_range);

                for (int face = 0; face < 6; ++face)
                {
                    PointShadowBeginFace(sm, face);

                    glm::mat4 face_matrix = PointShadowFaceMatrix(sm, face);
                    glUniformMatrix4fv(g_shadow_face_uniform, 1, GL_FALSE,
                                       glm::value_ptr(face_matrix));

                    for (size_t i = 0; i < g_Instances.size(); ++i)
                    {
                        // So os objetos da fase bloqueiam a luz; a casca da
                        // sala e as luminarias ficam de fora (ver scene.h).
                        if (!g_Instances[i].casts_shadow)
                            continue;

                        glm::mat4 light_model = InstanceModelMatrix(g_Instances[i]);
                        glUniformMatrix4fv(g_shadow_model_uniform, 1, GL_FALSE,
                                           glm::value_ptr(light_model));
                        DrawMeshGeometry(g_Instances[i].mesh.c_str());
                    }
                }
            }

            glEnable(GL_CULL_FACE);

            PointShadowEnd(fb_w, fb_h);
            glUseProgram(g_GpuProgramID);
        }

        // Deixa os dois cube maps acessiveis ao shader principal.
        PointShadowBindForReading(g_Shadow1);
        PointShadowBindForReading(g_Shadow2);
        glUniform1f(g_shadow_far_uniform, ShadowConfig::FAR_RANGE);
        glUniform1i(g_shadow_enabled_uniform,
                    (g_ShadowEnabled && g_Shadow1.ready) ? 1 : 0);

        // Enviamos as matrizes "view" e "projection" para a GPU.
        glUniformMatrix4fv(g_view_uniform       , 1 , GL_FALSE , glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform , 1 , GL_FALSE , glm::value_ptr(projection));

        // As duas luminarias. A luz 1 e pontual, no centro da faixa do teto;
        // a luz 2 e o spotlight do pendente. A posicao mandada aqui e a MESMA
        // usada para montar o cube map de cada uma, entao sombreamento e
        // sombra nunca discordam.
        glm::vec3 lamp1 = (g_LampP0 + g_LampP1) * 0.5f;
        glUniform4f(g_light1_pos_uniform, lamp1.x, lamp1.y, lamp1.z, 1.0f);
        glUniform3f(g_light1_color_uniform, 1.70f, 1.66f, 1.52f);

        glUniform4f(g_light2_pos_uniform,
                    g_Lamp2Pos.x, g_Lamp2Pos.y, g_Lamp2Pos.z, 1.0f);
        glUniform3f(g_light2_color_uniform, 1.70f, 1.66f, 1.52f);

        // O pendente aponta para baixo, com abertura de 45 graus. A borda
        // suaviza a partir de 34 graus.
        glUniform4f(g_light2_dir_uniform, 0.0f, -1.0f, 0.0f, 0.0f);
        glUniform1f(g_light2_cos_outer_uniform, 0.707f); // cos(45 graus)
        glUniform1f(g_light2_cos_inner_uniform, 0.829f); // cos(34 graus)

        // Ambiente hemisferico: mais claro vindo de cima que de baixo.
        // Ambiente mais baixo de proposito. Ele representa luz que ja ricocheteou
        // pela sala, entao NAO e cortado por sombra; se for alto demais, tapar
        // uma luminaria quase nao muda nada, porque o ambiente sustenta a cena
        // sozinho. Com estes valores, bloquear a luz central escurece a sala
        // em cerca de 30%.
        glUniform3f(g_ambient_sky_uniform,    0.30f, 0.30f, 0.29f);
        glUniform3f(g_ambient_ground_uniform, 0.17f, 0.18f, 0.17f);
        glUniform4f(g_camera_position_uniform,
                    camera_position_c.x, camera_position_c.y, camera_position_c.z, 1.0f);

        // Desenho da cena: um unico laco sobre a lista de instancias, no lugar
        // das chamadas fixas do template. Cada instancia manda a sua propria
        // Model matrix e o seu material.
        for (size_t i = 0; i < g_Instances.size(); ++i)
            DrawInstance(g_Instances[i]);

        // Mira central (+) no modo de 1a pessoa.
        if (g_Camera.mode == CAM_FIRST_PERSON)
        {
            float cw = TextRendering_CharWidth(window);
            float lh = TextRendering_LineHeight(window);
            TextRendering_PrintString(window, "+", -0.5f * cw, -0.5f * lh, 1.0f);
        }

        // Estado da mecanica, util na demonstracao e na depuracao.
        if (GrabIsHolding(g_Grab))
        {
            char buf[160];
            snprintf(buf, sizeof(buf),
                     "Carregando  |  distancia %.2f m  |  escala x%.2f%s",
                     g_Grab.cur_distance, g_Grab.cur_factor,
                     g_Grab.blocked ? "  |  SEM ESPACO" : "");
            TextRendering_PrintString(window, buf, -0.98f, 0.90f, 1.0f);
        }

        // Objetivo da fase e cronometro (M6, duas fases no M9).
        {
            // Quantos botoes da fase estao verdes, para a linha de objetivo.
            int active = 0;
            for (size_t k = 0; k < g_Level.buttons.size(); ++k)
                if (g_Level.buttons[k].active)
                    ++active;

            const int total_buttons = (int)g_Level.buttons.size();

            char goal[200];

            if (g_Level.game_won)
            {
                snprintf(goal, sizeof(goal), "JOGO CONCLUIDO em %.0f s!",
                         LevelTotalTime(g_Level));
                TextRendering_PrintString(window, goal, -0.98f, 0.82f, 2.0f);

                // Detalhe por fase numa linha menor, abaixo do aviso grande.
                snprintf(goal, sizeof(goal),
                         "Fase 1: %.0f s  |  fase 2: %.0f s  |  [N] jogar de novo",
                         g_Level.carried, g_Level.win_time);
                TextRendering_PrintString(window, goal, -0.98f, 0.72f, 1.0f);
            }
            else if (g_Level.won)
            {
                snprintf(goal, sizeof(goal),
                         "FASE %d CONCLUIDA em %.0f s!  Proxima fase...",
                         g_Level.phase + 1, g_Level.win_time);
                TextRendering_PrintString(window, goal, -0.98f, 0.82f, 2.0f);
            }
            else
            {
                if (g_Level.all_active)
                {
                    snprintf(goal, sizeof(goal),
                             "Porta aberta: %s  |  [N] reiniciar a fase",
                             (g_Level.phase == Phase::TWO)
                                 ? "suba no plato e entre no vao da saida"
                                 : "suba ate a saida elevada");
                }
                else if (total_buttons > 1)
                {
                    // Fase 2: dois botoes, e a folga do plato e a parte dificil.
                    snprintf(goal, sizeof(goal),
                             "Botoes verdes: %d de %d  |  embaixo do plato cabe de %.2f a %.2f m",
                             active, total_buttons,
                             Puzzle::MIN_ACTIVATE_HEIGHT, Platform::UNDER);
                }
                else
                {
                    snprintf(goal, sizeof(goal),
                             "Objetivo: ponha um objeto de %.1f m ou mais sobre o botao",
                             Puzzle::MIN_ACTIVATE_HEIGHT);
                }

                TextRendering_PrintString(window, goal, -0.98f, 0.82f, 1.0f);
            }

            // Cronometro: tempo da fase e tempo total do jogo.
            if (!g_Level.game_won)
            {
                char clock[120];
                snprintf(clock, sizeof(clock),
                         "Fase %d de %d  |  fase: %.0f s  |  total: %.0f s",
                         g_Level.phase + 1, Phase::COUNT,
                         g_Level.won ? g_Level.win_time : g_Level.elapsed,
                         LevelTotalTime(g_Level));
                TextRendering_PrintString(window, clock, -0.98f, 0.74f, 1.0f);
            }
        }

        // Informacoes de estado do jogador e da camera no canto inferior.
        TextRendering_ShowEulerAngles(window);

        // Imprimimos na informação sobre a matriz de projeção sendo utilizada.
        TextRendering_ShowProjection(window);

        // Imprimimos na tela informação sobre o número de quadros renderizados
        // por segundo (frames per second).
        TextRendering_ShowFramesPerSecond(window);

        // O framebuffer onde OpenGL executa as operações de renderização não
        // é o mesmo que está sendo mostrado para o usuário, caso contrário
        // seria possível ver artefatos conhecidos como "screen tearing". A
        // chamada abaixo faz a troca dos buffers, mostrando para o usuário
        // tudo que foi renderizado pelas funções acima.
        // Veja o link: https://en.wikipedia.org/w/index.php?title=Multiple_buffering&oldid=793452829#Double_buffering_in_computer_graphics
        glfwSwapBuffers(window);

        // Verificamos com o sistema operacional se houve alguma interação do
        // usuário (teclado, mouse, ...). Caso positivo, as funções de callback
        // definidas anteriormente usando glfwSet*Callback() serão chamadas
        // pela biblioteca GLFW.
        glfwPollEvents();
    }

    PointShadowDestroy(g_Shadow1);
    PointShadowDestroy(g_Shadow2);

    // Finalizamos o uso dos recursos do sistema operacional
    glfwTerminate();

    // Fim do programa
    return 0;
}

// Função que carrega uma imagem para ser utilizada como textura
void LoadTextureImage(const char* filename)
{
    printf("Carregando imagem \"%s\"... ", filename);

    // Primeiro fazemos a leitura da imagem do disco
    stbi_set_flip_vertically_on_load(true);
    int width;
    int height;
    int channels;
    unsigned char *data = stbi_load(filename, &width, &height, &channels, 3);

    if ( data == NULL )
    {
        fprintf(stderr, "ERROR: Cannot open image file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }

    printf("OK (%dx%d).\n", width, height);

    // Agora criamos objetos na GPU com OpenGL para armazenar a textura
    GLuint texture_id;
    GLuint sampler_id;
    glGenTextures(1, &texture_id);
    glGenSamplers(1, &sampler_id);

    // Veja slides 95-96 do documento Aula_20_Mapeamento_de_Texturas.pdf
    // GL_REPEAT (e nao CLAMP) porque as paredes repetem a textura varias vezes
    // ao longo da sua extensao. Ver uv_mode == UV_WORLD no fragment shader.
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Parâmetros de amostragem da textura.
    glSamplerParameteri(sampler_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(sampler_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Agora enviamos a imagem lida do disco para a GPU
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

    GLuint textureunit = g_NumLoadedTextures;
    glActiveTexture(GL_TEXTURE0 + textureunit);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindSampler(textureunit, sampler_id);

    stbi_image_free(data);

    g_NumLoadedTextures += 1;
}

// Função que desenha um objeto armazenado em g_VirtualScene. Veja definição
// dos objetos na função BuildTrianglesAndAddToVirtualScene().
void DrawVirtualObject(const char* object_name)
{
    // "Ligamos" o VAO. Informamos que queremos utilizar os atributos de
    // vértices apontados pelo VAO criado pela função BuildTrianglesAndAddToVirtualScene(). Veja
    // comentários detalhados dentro da definição de BuildTrianglesAndAddToVirtualScene().
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);

    // Setamos as variáveis "bbox_min" e "bbox_max" do fragment shader
    // com os parâmetros da axis-aligned bounding box (AABB) do modelo.
    glm::vec3 bbox_min = g_VirtualScene[object_name].bbox_min;
    glm::vec3 bbox_max = g_VirtualScene[object_name].bbox_max;
    glUniform4f(g_bbox_min_uniform, bbox_min.x, bbox_min.y, bbox_min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, bbox_max.x, bbox_max.y, bbox_max.z, 1.0f);

    // Pedimos para a GPU rasterizar os vértices dos eixos XYZ
    // apontados pelo VAO como linhas. Veja a definição de
    // g_VirtualScene[""] dentro da função BuildTrianglesAndAddToVirtualScene(), e veja
    // a documentação da função glDrawElements() em
    // http://docs.gl/gl3/glDrawElements.
    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void*)(g_VirtualScene[object_name].first_index * sizeof(GLuint))
    );

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Função que carrega os shaders de vértices e de fragmentos que serão
// utilizados para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
//
// Desenha uma instancia da cena: envia a Model matrix e os parametros do
// material, e chama o desenho da malha correspondente.
// Desenha apenas a geometria de uma malha, sem tocar em nenhum uniform de
// material. Usada no passo de profundidade: la o programa de GPU ativo e o
// de sombra, que nao possui os uniforms do shader principal, e escrever neles
// com as localizacoes do outro programa corromperia estado.
void DrawMeshGeometry(const char* object_name)
{
    std::map<std::string, SceneObject>::const_iterator it =
        g_VirtualScene.find(object_name);
    if (it == g_VirtualScene.end())
        return;

    glBindVertexArray(it->second.vertex_array_object_id);
    glDrawElements(it->second.rendering_mode,
                   it->second.num_indices,
                   GL_UNSIGNED_INT,
                   (void*)(it->second.first_index * sizeof(GLuint)));
    glBindVertexArray(0);
}

void DrawInstance(const Instance& inst)
{
    glm::mat4 model = InstanceModelMatrix(inst);
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));

    glUniform1i(g_uv_mode_uniform,   inst.mat.uv_mode);
    glUniform1f(g_uv_scale_uniform,  inst.mat.uv_scale);
    glUniform1i(g_tex_id_uniform,    inst.mat.texture_id);
    glUniform1f(g_ks_uniform,        inst.mat.ks);
    glUniform1f(g_shininess_uniform, inst.mat.shininess);
    glUniform1i(g_pattern_uniform,      inst.mat.pattern);
    glUniform1f(g_emissive_uniform,     inst.mat.emissive);
    glUniform1i(g_shading_mode_uniform, inst.mat.shading);

    DrawVirtualObject(inst.mesh.c_str());
}

// Devolve a AABB em coordenadas de mundo de cada instancia solida da cena.
// A bounding box LOCAL vem de g_VirtualScene, preenchida pelo carregador de
// OBJ; InstanceCollisionBox (scene.cpp) leva para mundo do mesmo jeito que a
// fisica (8 cantos com AABBTransform para o cenario e caixas; forma do corpo
// para bola e peao inclinados, ver rigid.h).
std::vector<AABB> BuildSolidAABBs(std::vector<int>* out_instance_of_box)
{
    std::vector<AABB> boxes;
    boxes.reserve(g_Instances.size());

    if (out_instance_of_box)
    {
        out_instance_of_box->clear();
        out_instance_of_box->reserve(g_Instances.size());
    }

    for (size_t i = 0; i < g_Instances.size(); ++i)
    {
        const Instance& inst = g_Instances[i];
        if (!inst.solid)
            continue;

        std::map<std::string, SceneObject>::const_iterator it =
            g_VirtualScene.find(inst.mesh);
        if (it == g_VirtualScene.end())
            continue;

        // InstanceCollisionBox (scene.cpp) e quem sabe que a porta colide
        // com a espessura inteira da parede, embora seja desenhada mais fina.
        boxes.push_back(InstanceCollisionBox((int)i,
                                             it->second.bbox_min,
                                             it->second.bbox_max));

        // As instancias nao solidas sao puladas, entao o indice da caixa NAO e
        // o indice da instancia. Este vetor paralelo faz a correspondencia,
        // necessaria para o picking saber qual objeto foi atingido.
        if (out_instance_of_box)
            out_instance_of_box->push_back((int)i);
    }

    return boxes;
}

// Bounding box LOCAL de uma malha ja carregada. Declarada em grab.h para que
// aquele modulo nao precise conhecer g_VirtualScene nem OpenGL.
bool GetMeshLocalBBox(const std::string& mesh, glm::vec3* out_min, glm::vec3* out_max)
{
    std::map<std::string, SceneObject>::const_iterator it = g_VirtualScene.find(mesh);
    if (it == g_VirtualScene.end())
        return false;

    if (out_min) *out_min = it->second.bbox_min;
    if (out_max) *out_max = it->second.bbox_max;
    return true;
}

// Centro da AABB em coordenadas de mundo para a instancia "idx". Usado pela
// camera look-at para orbitar o centro geometrico real do objeto (mesmo quando
// a origem do OBJ fica na base da malha, como no coelho).
//
// A caixa vem de InstanceCollisionBox, a MESMA que a fisica usa (M8): para um
// objeto inclinado, a bola e o peao ela e calculada pela forma do corpo
// (rigid.h, BodyWorldAABB) e nao pelos 8 cantos. Como essas caixas sao
// simetricas em torno do centro do corpo, o centro delas e o centro de massa
// que a fisica faz cair, tombar e rolar, e a camera orbita exatamente ele.
glm::vec3 InstanceWorldCenter(int idx)
{
    if (idx < 0 || idx >= (int)g_Instances.size())
        return glm::vec3(0.0f, Room::HEIGHT * 0.5f, 0.0f);

    const Instance& inst = g_Instances[idx];
    glm::vec3 local_min, local_max;
    if (GetMeshLocalBBox(inst.mesh, &local_min, &local_max))
    {
        AABB box = InstanceCollisionBox(idx, local_min, local_max);
        return AABBCenter(box);
    }

    return inst.pos;
}

void LoadShadersFromFiles()
{
    // Note que o caminho para os arquivos "shader_vertex.glsl" e
    // "shader_fragment.glsl" estão fixados, sendo que assumimos a existência
    // da seguinte estrutura no sistema de arquivos:
    //
    //    + FCG_Lab_01/
    //    |
    //    +--+ bin/
    //    |  |
    //    |  +--+ Release/  (ou Debug/ ou Linux/)
    //    |     |
    //    |     o-- main.exe
    //    |
    //    +--+ src/
    //       |
    //       o-- shader_vertex.glsl
    //       |
    //       o-- shader_fragment.glsl
    //
    GLuint vertex_shader_id = LoadShader_Vertex("../../src/shader_vertex.glsl");
    GLuint fragment_shader_id = LoadShader_Fragment("../../src/shader_fragment.glsl");

    // Deletamos o programa de GPU anterior, caso ele exista.
    if ( g_GpuProgramID != 0 )
        glDeleteProgram(g_GpuProgramID);

    // Criamos um programa de GPU utilizando os shaders carregados acima.
    g_GpuProgramID = CreateGpuProgram(vertex_shader_id, fragment_shader_id);

    // Buscamos o endereço das variáveis definidas dentro do Vertex Shader.
    // Utilizaremos estas variáveis para enviar dados para a placa de vídeo
    // (GPU)! Veja arquivo "shader_vertex.glsl" e "shader_fragment.glsl".
    g_model_uniform      = glGetUniformLocation(g_GpuProgramID, "model"); // Variável da matriz "model"
    g_view_uniform       = glGetUniformLocation(g_GpuProgramID, "view"); // Variável da matriz "view" em shader_vertex.glsl
    g_projection_uniform = glGetUniformLocation(g_GpuProgramID, "projection"); // Variável da matriz "projection" em shader_vertex.glsl
    g_bbox_min_uniform   = glGetUniformLocation(g_GpuProgramID, "bbox_min");
    g_bbox_max_uniform   = glGetUniformLocation(g_GpuProgramID, "bbox_max");

    g_uv_mode_uniform    = glGetUniformLocation(g_GpuProgramID, "uv_mode");
    g_uv_scale_uniform   = glGetUniformLocation(g_GpuProgramID, "uv_scale");
    g_tex_id_uniform     = glGetUniformLocation(g_GpuProgramID, "tex_id");
    g_ks_uniform         = glGetUniformLocation(g_GpuProgramID, "ks");
    g_shininess_uniform  = glGetUniformLocation(g_GpuProgramID, "shininess");

    g_pattern_uniform      = glGetUniformLocation(g_GpuProgramID, "pattern");
    g_emissive_uniform     = glGetUniformLocation(g_GpuProgramID, "emissive");
    g_shading_mode_uniform = glGetUniformLocation(g_GpuProgramID, "shading_mode");

    g_light1_pos_uniform       = glGetUniformLocation(g_GpuProgramID, "light1_pos");
    g_light1_color_uniform     = glGetUniformLocation(g_GpuProgramID, "light1_color");
    g_light2_pos_uniform       = glGetUniformLocation(g_GpuProgramID, "light2_pos");
    g_light2_color_uniform     = glGetUniformLocation(g_GpuProgramID, "light2_color");
    g_light2_dir_uniform       = glGetUniformLocation(g_GpuProgramID, "light2_dir");
    g_light2_cos_outer_uniform = glGetUniformLocation(g_GpuProgramID, "light2_cos_outer");
    g_light2_cos_inner_uniform = glGetUniformLocation(g_GpuProgramID, "light2_cos_inner");
    g_ambient_sky_uniform     = glGetUniformLocation(g_GpuProgramID, "ambient_sky");
    g_ambient_ground_uniform  = glGetUniformLocation(g_GpuProgramID, "ambient_ground");
    g_camera_position_uniform = glGetUniformLocation(g_GpuProgramID, "camera_position");

    g_shadow_far_uniform         = glGetUniformLocation(g_GpuProgramID, "shadow_far");
    g_shadow_enabled_uniform     = glGetUniformLocation(g_GpuProgramID, "shadow_enabled");

    // Variáveis em "shader_fragment.glsl" para acesso das imagens de textura
    glUseProgram(g_GpuProgramID);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage0"), 0);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage1"), 1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage2"), 2);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage3"), 3);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage4"), 4);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage5"), 5);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "ShadowCube1"),
                ShadowConfig::TEXTURE_UNIT_1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "ShadowCube2"),
                ShadowConfig::TEXTURE_UNIT_2);
    glUseProgram(0);

    // -----------------------------------------------------------------------
    // Segundo programa de GPU: o passo de profundidade do shadow mapping.
    // Ele renderiza a cena do ponto de vista da luz e nao produz cor nenhuma.
    // -----------------------------------------------------------------------
    GLuint shadow_vs = LoadShader_Vertex("../../src/shader_shadow_vertex.glsl");
    GLuint shadow_fs = LoadShader_Fragment("../../src/shader_shadow_fragment.glsl");

    if (g_ShadowProgramID != 0)
        glDeleteProgram(g_ShadowProgramID);

    g_ShadowProgramID = CreateGpuProgram(shadow_vs, shadow_fs);

    g_shadow_model_uniform      = glGetUniformLocation(g_ShadowProgramID, "model");
    g_shadow_face_uniform       = glGetUniformLocation(g_ShadowProgramID, "light_face_matrix");
    g_shadow_lightpos_uniform   = glGetUniformLocation(g_ShadowProgramID, "light_position");
    g_shadow_far_range_uniform  = glGetUniformLocation(g_ShadowProgramID, "far_range");
}

// Função que pega a matriz M e guarda a mesma no topo da pilha
void PushMatrix(glm::mat4 M)
{
    g_MatrixStack.push(M);
}

// Função que remove a matriz atualmente no topo da pilha e armazena a mesma na variável M
void PopMatrix(glm::mat4& M)
{
    if ( g_MatrixStack.empty() )
    {
        M = Matrix_Identity();
    }
    else
    {
        M = g_MatrixStack.top();
        g_MatrixStack.pop();
    }
}

// Função que computa as normais de um ObjModel, caso elas não tenham sido
// especificadas dentro do arquivo ".obj"
void ComputeNormals(ObjModel* model)
{
    if ( !model->attrib.normals.empty() )
        return;

    // Primeiro computamos as normais para todos os TRIÂNGULOS.
    // Segundo, computamos as normais dos VÉRTICES através do método proposto
    // por Gouraud, onde a normal de cada vértice vai ser a média das normais de
    // todas as faces que compartilham este vértice e que pertencem ao mesmo "smoothing group".

    // Obtemos a lista dos smoothing groups que existem no objeto
    std::set<unsigned int> sgroup_ids;
    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        assert(model->shapes[shape].mesh.smoothing_group_ids.size() == num_triangles);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);
            unsigned int sgroup = model->shapes[shape].mesh.smoothing_group_ids[triangle];
            assert(sgroup >= 0);
            sgroup_ids.insert(sgroup);
        }
    }

    size_t num_vertices = model->attrib.vertices.size() / 3;
    model->attrib.normals.reserve( 3*num_vertices );

    // Processamos um smoothing group por vez
    for (const unsigned int & sgroup : sgroup_ids)
    {
        std::vector<int> num_triangles_per_vertex(num_vertices, 0);
        std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f,0.0f,0.0f,0.0f));

        // Acumulamos as normais dos vértices de todos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                glm::vec4  vertices[3];
                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                    const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                    const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                    vertices[vertex] = glm::vec4(vx,vy,vz,1.0);
                }

                const glm::vec4  a = vertices[0];
                const glm::vec4  b = vertices[1];
                const glm::vec4  c = vertices[2];

                const glm::vec4  n = crossproduct(b-a,c-a);

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    num_triangles_per_vertex[idx.vertex_index] += 1;
                    vertex_normals[idx.vertex_index] += n;
                }
            }
        }

        // Computamos a média das normais acumuladas
        std::vector<size_t> normal_indices(num_vertices, 0);

        for (size_t vertex_index = 0; vertex_index < vertex_normals.size(); ++vertex_index)
        {
            if (num_triangles_per_vertex[vertex_index] == 0)
                continue;

            glm::vec4 n = vertex_normals[vertex_index] / (float)num_triangles_per_vertex[vertex_index];
            n /= norm(n);

            model->attrib.normals.push_back( n.x );
            model->attrib.normals.push_back( n.y );
            model->attrib.normals.push_back( n.z );

            size_t normal_index = (model->attrib.normals.size() / 3) - 1;
            normal_indices[vertex_index] = normal_index;
        }

        // Escrevemos os índices das normais para os vértices dos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    model->shapes[shape].mesh.indices[3*triangle + vertex].normal_index =
                        normal_indices[ idx.vertex_index ];
                }
            }
        }

    }
}

// Constrói triângulos para futura renderização a partir de um ObjModel.
void BuildTrianglesAndAddToVirtualScene(ObjModel* model)
{
    GLuint vertex_array_object_id;
    glGenVertexArrays(1, &vertex_array_object_id);
    glBindVertexArray(vertex_array_object_id);

    std::vector<GLuint> indices;
    std::vector<float>  model_coefficients;
    std::vector<float>  normal_coefficients;
    std::vector<float>  texture_coefficients;

    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t first_index = indices.size();
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        // Em 2026-05-18, corrigido bug encontrado pelo aluno Arthur Prediger:
        // std::numeric_limits<float>::min() retorna o menor valor positivo
        // normalizado representável, não o menor valor possível (negativo). Para
        // inicializar o limite máximo da bounding box com um valor "muito
        // pequeno", deve ser usado std::numeric_limits<float>::lowest()
        const float minval = std::numeric_limits<float>::lowest();
        const float maxval = std::numeric_limits<float>::max();

        glm::vec3 bbox_min = glm::vec3(maxval,maxval,maxval);
        glm::vec3 bbox_max = glm::vec3(minval,minval,minval);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);

            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];

                indices.push_back(first_index + 3*triangle + vertex);

                const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                //printf("tri %d vert %d = (%.2f, %.2f, %.2f)\n", (int)triangle, (int)vertex, vx, vy, vz);
                model_coefficients.push_back( vx ); // X
                model_coefficients.push_back( vy ); // Y
                model_coefficients.push_back( vz ); // Z
                model_coefficients.push_back( 1.0f ); // W

                bbox_min.x = std::min(bbox_min.x, vx);
                bbox_min.y = std::min(bbox_min.y, vy);
                bbox_min.z = std::min(bbox_min.z, vz);
                bbox_max.x = std::max(bbox_max.x, vx);
                bbox_max.y = std::max(bbox_max.y, vy);
                bbox_max.z = std::max(bbox_max.z, vz);

                // Inspecionando o código da tinyobjloader, o aluno Bernardo
                // Sulzbach (2017/1) apontou que a maneira correta de testar se
                // existem normais e coordenadas de textura no ObjModel é
                // comparando se o índice retornado é -1. Fazemos isso abaixo.

                if ( idx.normal_index != -1 )
                {
                    const float nx = model->attrib.normals[3*idx.normal_index + 0];
                    const float ny = model->attrib.normals[3*idx.normal_index + 1];
                    const float nz = model->attrib.normals[3*idx.normal_index + 2];
                    normal_coefficients.push_back( nx ); // X
                    normal_coefficients.push_back( ny ); // Y
                    normal_coefficients.push_back( nz ); // Z
                    normal_coefficients.push_back( 0.0f ); // W
                }

                if ( idx.texcoord_index != -1 )
                {
                    const float u = model->attrib.texcoords[2*idx.texcoord_index + 0];
                    const float v = model->attrib.texcoords[2*idx.texcoord_index + 1];
                    texture_coefficients.push_back( u );
                    texture_coefficients.push_back( v );
                }
            }
        }

        size_t last_index = indices.size() - 1;

        SceneObject theobject;
        theobject.name           = model->shapes[shape].name;
        theobject.first_index    = first_index; // Primeiro índice
        theobject.num_indices    = last_index - first_index + 1; // Número de indices
        theobject.rendering_mode = GL_TRIANGLES;       // Índices correspondem ao tipo de rasterização GL_TRIANGLES.
        theobject.vertex_array_object_id = vertex_array_object_id;

        theobject.bbox_min = bbox_min;
        theobject.bbox_max = bbox_max;

        g_VirtualScene[model->shapes[shape].name] = theobject;
    }

    GLuint VBO_model_coefficients_id;
    glGenBuffers(1, &VBO_model_coefficients_id);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_model_coefficients_id);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, model_coefficients.size() * sizeof(float), model_coefficients.data());
    GLuint location = 0; // "(location = 0)" em "shader_vertex.glsl"
    GLint  number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
    glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(location);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if ( !normal_coefficients.empty() )
    {
        GLuint VBO_normal_coefficients_id;
        glGenBuffers(1, &VBO_normal_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_normal_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, normal_coefficients.size() * sizeof(float), normal_coefficients.data());
        location = 1; // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if ( !texture_coefficients.empty() )
    {
        GLuint VBO_texture_coefficients_id;
        glGenBuffers(1, &VBO_texture_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_texture_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, texture_coefficients.size() * sizeof(float), texture_coefficients.data());
        location = 2; // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 2; // vec2 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    GLuint indices_id;
    glGenBuffers(1, &indices_id);

    // "Ligamos" o buffer. Note que o tipo agora é GL_ELEMENT_ARRAY_BUFFER.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indices.size() * sizeof(GLuint), indices.data());
    // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); // XXX Errado!
    //

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Carrega um Vertex Shader de um arquivo GLSL. Veja definição de LoadShader() abaixo.
GLuint LoadShader_Vertex(const char* filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos vértices.
    GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, vertex_shader_id);

    // Retorna o ID gerado acima
    return vertex_shader_id;
}

// Carrega um Fragment Shader de um arquivo GLSL . Veja definição de LoadShader() abaixo.
GLuint LoadShader_Fragment(const char* filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos fragmentos.
    GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, fragment_shader_id);

    // Retorna o ID gerado acima
    return fragment_shader_id;
}

// Função auxilar, utilizada pelas duas funções acima. Carrega código de GPU de
// um arquivo GLSL e faz sua compilação.
void LoadShader(const char* filename, GLuint shader_id)
{
    // Lemos o arquivo de texto indicado pela variável "filename"
    // e colocamos seu conteúdo em memória, apontado pela variável
    // "shader_string".
    std::ifstream file;
    try {
        file.exceptions(std::ifstream::failbit);
        file.open(filename);
    } catch ( std::exception& e ) {
        fprintf(stderr, "ERROR: Cannot open file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }
    std::stringstream shader;
    shader << file.rdbuf();
    std::string str = shader.str();
    const GLchar* shader_string = str.c_str();
    const GLint   shader_string_length = static_cast<GLint>( str.length() );

    // Define o código do shader GLSL, contido na string "shader_string"
    glShaderSource(shader_id, 1, &shader_string, &shader_string_length);

    // Compila o código do shader GLSL (em tempo de execução)
    glCompileShader(shader_id);

    // Verificamos se ocorreu algum erro ou "warning" durante a compilação
    GLint compiled_ok;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);

    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);

    // Alocamos memória para guardar o log de compilação.
    // A chamada "new" em C++ é equivalente ao "malloc()" do C.
    GLchar* log = new GLchar[log_length];
    glGetShaderInfoLog(shader_id, log_length, &log_length, log);

    // Imprime no terminal qualquer erro ou "warning" de compilação
    if ( log_length != 0 )
    {
        std::string  output;

        if ( !compiled_ok )
        {
            output += "ERROR: OpenGL compilation of \"";
            output += filename;
            output += "\" failed.\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }
        else
        {
            output += "WARNING: OpenGL compilation of \"";
            output += filename;
            output += "\".\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }

        fprintf(stderr, "%s", output.c_str());
    }

    // A chamada "delete" em C++ é equivalente ao "free()" do C
    delete [] log;
}

// Esta função cria um programa de GPU, o qual contém obrigatoriamente um
// Vertex Shader e um Fragment Shader.
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    // Criamos um identificador (ID) para este programa de GPU
    GLuint program_id = glCreateProgram();

    // Definição dos dois shaders GLSL que devem ser executados pelo programa
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);

    // Linkagem dos shaders acima ao programa
    glLinkProgram(program_id);

    // Verificamos se ocorreu algum erro durante a linkagem
    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);

    // Imprime no terminal qualquer erro de linkagem
    if ( linked_ok == GL_FALSE )
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);

        // Alocamos memória para guardar o log de compilação.
        // A chamada "new" em C++ é equivalente ao "malloc()" do C.
        GLchar* log = new GLchar[log_length];

        glGetProgramInfoLog(program_id, log_length, &log_length, log);

        std::string output;

        output += "ERROR: OpenGL linking of program failed.\n";
        output += "== Start of link log\n";
        output += log;
        output += "\n== End of link log\n";

        // A chamada "delete" em C++ é equivalente ao "free()" do C
        delete [] log;

        fprintf(stderr, "%s", output.c_str());
    }

    // Os "Shader Objects" podem ser marcados para deleção após serem linkados 
    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    // Retornamos o ID gerado acima
    return program_id;
}

// Definição da função que será chamada sempre que a janela do sistema
// operacional for redimensionada, por consequência alterando o tamanho do
// "framebuffer" (região de memória onde são armazenados os pixels da imagem).
void FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    // Indicamos que queremos renderizar em toda região do framebuffer. A
    // função "glViewport" define o mapeamento das "normalized device
    // coordinates" (NDC) para "pixel coordinates".  Essa é a operação de
    // "Screen Mapping" ou "Viewport Mapping" vista em aula ({+ViewportMapping2+}).
    glViewport(0, 0, width, height);

    // Atualizamos também a razão que define a proporção da janela (largura /
    // altura), a qual será utilizada na definição das matrizes de projeção,
    // tal que não ocorra distorções durante o processo de "Screen Mapping"
    // acima, quando NDC é mapeado para coordenadas de pixels. Veja slides 205-215 do documento Aula_09_Projecoes.pdf.
    //
    // O cast para float é necessário pois números inteiros são arredondados ao
    // serem divididos!
    g_ScreenRatio = (float)width / height;
}

// Variáveis globais que armazenam a última posição do cursor do mouse, para
// que possamos calcular quanto que o mouse se movimentou entre dois instantes
// de tempo. Utilizadas no callback CursorPosCallback() abaixo.
double g_LastCursorPosX, g_LastCursorPosY;

// Função callback chamada sempre que o usuário aperta algum dos botões do mouse
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_LeftMouseButtonPressed = true;

        // Pegar / soltar objeto (M2). So faz sentido na camera em 1a pessoa.
        if (g_Camera.mode == CAM_FIRST_PERSON)
        {
            if (g_CursorLocked)
            {
                // Cursor capturado: a mira e o "+" no centro da tela.
                g_GrabNdcX = 0.0;
                g_GrabNdcY = 0.0;
            }
            else
            {
                // Cursor livre: usamos a posicao real do ponteiro, convertida
                // para NDC. O eixo Y da tela cresce para baixo e o de NDC para
                // cima, por isso o sinal invertido.
                int w = 0, h = 0;
                glfwGetWindowSize(window, &w, &h);

                double cx = 0.0, cy = 0.0;
                glfwGetCursorPos(window, &cx, &cy);

                g_GrabNdcX = (w > 0) ? (2.0*cx/(double)w - 1.0) : 0.0;
                g_GrabNdcY = (h > 0) ? (1.0 - 2.0*cy/(double)h) : 0.0;
            }

            g_GrabRequest = true;
        }
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        g_LeftMouseButtonPressed = false;

        // Segurar para carregar: soltar o botao em 1a pessoa larga o objeto
        // (M6). Na camera look-at o objeto permanece suspenso para inspecao.
        if (GrabConfig::HOLD_TO_CARRY && g_Camera.mode == CAM_FIRST_PERSON)
            g_GrabDropPending = true;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_RightMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE)
    {
        g_RightMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_MiddleMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE)
    {
        g_MiddleMouseButtonPressed = false;
    }
}

// Função callback chamada sempre que o usuário movimentar o cursor do mouse em
// cima da janela OpenGL.
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (g_FirstMouse)
    {
        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
        g_FirstMouse     = false;
        return;
    }

    float dx = (float)(xpos - g_LastCursorPosX);
    float dy = (float)(ypos - g_LastCursorPosY);
    g_LastCursorPosX = xpos;
    g_LastCursorPosY = ypos;

    // No modo de cursor capturado (padrao da 1a pessoa) o simples movimento do
    // mouse gira a camera; se o cursor estiver solto (TAB), ainda e possivel
    // girar segurando o botao esquerdo.
    if (g_CursorLocked || g_LeftMouseButtonPressed)
    {
        CameraProcessMouse(g_Camera, dx, dy);
    }
}

// Função callback chamada sempre que o usuário movimenta a "rodinha" do mouse.
void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    // Em 1a pessoa com um objeto na mao, a roda aproxima ou afasta o objeto.
    // Como a escala e derivada da distancia, isso e justamente o que o jogador
    // percebe como "aumentar e diminuir" o objeto. Na camera look-at, a roda
    // ajusta a distancia da orbita ao redor do objeto observado.
    if (g_Camera.mode == CAM_FIRST_PERSON && GrabIsHolding(g_Grab))
        GrabAdjustReach(g_Grab, (float)yoffset);
    else
        CameraProcessScroll(g_Camera, (float)yoffset);
}

void Correcao_KeyCallback(int key, int action, int mod);

// Definição da função que será chamada sempre que o usuário pressionar alguma
// tecla do teclado. Veja http://www.glfw.org/docs/latest/input_guide.html#input_key
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mod)
{
    // =======================
    // Não modifique esta chamada! Ela é utilizada para correção automatizada dos
    // laboratórios. Deve ser sempre o primeiro comando desta função KeyCallback().
    Correcao_KeyCallback(key, action, mod);
    // =======================

    // Se o usuário pressionar a tecla ESC, fechamos a janela.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // ------------------------------------------------------------------
    // Controles de movimentacao do jogador (WASD + Espaco).
    // Guardamos o estado pressionado/solto para que o deslocamento seja
    // integrado continuamente a cada quadro multiplicado por g_DeltaTime.
    // ------------------------------------------------------------------
    if (key == GLFW_KEY_W)
    {
        if (action == GLFW_PRESS)   g_PlayerInput.forward = true;
        if (action == GLFW_RELEASE) g_PlayerInput.forward = false;
    }
    if (key == GLFW_KEY_S)
    {
        if (action == GLFW_PRESS)   g_PlayerInput.backward = true;
        if (action == GLFW_RELEASE) g_PlayerInput.backward = false;
    }
    if (key == GLFW_KEY_A)
    {
        if (action == GLFW_PRESS)   g_PlayerInput.left = true;
        if (action == GLFW_RELEASE) g_PlayerInput.left = false;
    }
    if (key == GLFW_KEY_D)
    {
        if (action == GLFW_PRESS)   g_PlayerInput.right = true;
        if (action == GLFW_RELEASE) g_PlayerInput.right = false;
    }
    if (key == GLFW_KEY_SPACE)
    {
        if (action == GLFW_PRESS)   g_PlayerInput.jump = true;
        if (action == GLFW_RELEASE) g_PlayerInput.jump = false;
    }

    // Tecla C: alterna entre a camera em 1a pessoa e a camera look-at.
    // L liga e desliga a sombra, para demonstrar na apresentacao o quanto ela
    // muda a percepcao de tamanho do objeto.
    if (key == GLFW_KEY_L && action == GLFW_PRESS)
    {
        g_ShadowEnabled = !g_ShadowEnabled;
    }

    // Q e E giram o objeto que esta na mao (transformacao de rotacao
    // controlada pelo usuario, aplicada ao OBJETO e nao a camera).
    if (key == GLFW_KEY_Q)
    {
        if (action == GLFW_PRESS)   g_RotateObjLeft = true;
        if (action == GLFW_RELEASE) g_RotateObjLeft = false;
    }
    if (key == GLFW_KEY_E)
    {
        if (action == GLFW_PRESS)   g_RotateObjRight = true;
        if (action == GLFW_RELEASE) g_RotateObjRight = false;
    }

    // Tecla C: alterna entre a camera em 1a pessoa e a camera look-at.
    // Tecla V: troca o objeto observado pela camera look-at.
    if (key == GLFW_KEY_C && action == GLFW_PRESS)
    {
        g_ToggleCameraRequest = true;
    }
    if (key == GLFW_KEY_V && action == GLFW_PRESS)
    {
        g_CycleLookAtRequest = true;
    }

    // Tecla N: reinicia a fase (M6).
    if (key == GLFW_KEY_N && action == GLFW_PRESS)
    {
        g_RestartRequest = true;
    }

    // Tecla TAB: prende/solta o cursor do mouse na janela.
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
    {
        g_CursorLocked = !g_CursorLocked;
        g_FirstMouse   = true;
        glfwSetInputMode(window, GLFW_CURSOR,
                         g_CursorLocked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }

    // Se o usuário apertar a tecla P, utilizamos projeção perspectiva.
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = true;
    }

    // Se o usuário apertar a tecla O, utilizamos projeção ortográfica.
    if (key == GLFW_KEY_O && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = false;
    }

    // Se o usuário apertar a tecla H, fazemos um "toggle" do texto informativo mostrado na tela.
    if (key == GLFW_KEY_H && action == GLFW_PRESS)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    // Se o usuário apertar a tecla R, recarregamos os shaders dos arquivos "shader_fragment.glsl" e "shader_vertex.glsl".
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        LoadShadersFromFiles();
        fprintf(stdout,"Shaders recarregados!\n");
        fflush(stdout);
    }
}

// Definimos o callback para impressão de erros da GLFW no terminal
void ErrorCallback(int error, const char* description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}

// Esta função recebe um vértice com coordenadas de modelo p_model e passa o
// mesmo por todos os sistemas de coordenadas armazenados nas matrizes model,
// view, e projection; e escreve na tela as matrizes e pontos resultantes
// dessas transformações.
void TextRendering_ShowModelViewProjection(
    GLFWwindow* window,
    glm::mat4 projection,
    glm::mat4 view,
    glm::mat4 model,
    glm::vec4 p_model
)
{
    if ( !g_ShowInfoText )
        return;

    glm::vec4 p_world = model*p_model;
    glm::vec4 p_camera = view*p_world;
    glm::vec4 p_clip = projection*p_camera;
    glm::vec4 p_ndc = p_clip / p_clip.w;

    float pad = TextRendering_LineHeight(window);

    TextRendering_PrintString(window, " Model matrix             Model     In World Coords.", -1.0f, 1.0f-pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, model, p_model, -1.0f, 1.0f-2*pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f-6*pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f-7*pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f-8*pad, 1.0f);

    TextRendering_PrintString(window, " View matrix              World     In Camera Coords.", -1.0f, 1.0f-9*pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, view, p_world, -1.0f, 1.0f-10*pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f-14*pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f-15*pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f-16*pad, 1.0f);

    TextRendering_PrintString(window, " Projection matrix        Camera                    In NDC", -1.0f, 1.0f-17*pad, 1.0f);
    TextRendering_PrintMatrixVectorProductDivW(window, projection, p_camera, -1.0f, 1.0f-18*pad, 1.0f);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    glm::vec2 a = glm::vec2(-1, -1);
    glm::vec2 b = glm::vec2(+1, +1);
    glm::vec2 p = glm::vec2( 0,  0);
    glm::vec2 q = glm::vec2(width, height);

    glm::mat4 viewport_mapping = Matrix(
        (q.x - p.x)/(b.x-a.x), 0.0f, 0.0f, (b.x*p.x - a.x*q.x)/(b.x-a.x),
        0.0f, (q.y - p.y)/(b.y-a.y), 0.0f, (b.y*p.y - a.y*q.y)/(b.y-a.y),
        0.0f , 0.0f , 1.0f , 0.0f ,
        0.0f , 0.0f , 0.0f , 1.0f
    );

    TextRendering_PrintString(window, "                                                       |  ", -1.0f, 1.0f-22*pad, 1.0f);
    TextRendering_PrintString(window, "                            .--------------------------'  ", -1.0f, 1.0f-23*pad, 1.0f);
    TextRendering_PrintString(window, "                            V                           ", -1.0f, 1.0f-24*pad, 1.0f);

    TextRendering_PrintString(window, " Viewport matrix           NDC      In Pixel Coords.", -1.0f, 1.0f-25*pad, 1.0f);
    TextRendering_PrintMatrixVectorProductMoreDigits(window, viewport_mapping, p_ndc, -1.0f, 1.0f-26*pad, 1.0f);
}

// Exibe no canto inferior esquerdo o modo da camera, posicao e orientacao.
void TextRendering_ShowEulerAngles(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    float pad = TextRendering_LineHeight(window);

    char buffer[160];
    if (g_Camera.mode == CAM_FIRST_PERSON)
    {
        snprintf(buffer, sizeof(buffer),
                 "[1a Pessoa] Pos: (%.2f, %.2f, %.2f) | Yaw: %.2f Pitch: %.2f | Chao: %s | [C] Look-At",
                 g_Player.pos.x, g_Player.pos.y, g_Player.pos.z,
                 g_Camera.yaw, g_Camera.pitch,
                 g_Player.on_ground ? "sim" : "nao");
    }
    else
    {
        const char* target_name = "cena";
        const char* shading_str = "Phong";
        const char* motion_str  = "";   // estado de movimento (M8), so pegaveis
        if (g_Camera.lookat_instance >= 0 && g_Camera.lookat_instance < (int)g_Instances.size())
        {
            const Instance& ti = g_Instances[g_Camera.lookat_instance];
            target_name = (g_Camera.lookat_instance == g_BezierInstance) ? "esfera (Bezier)" : ti.mesh.c_str();
            shading_str = (ti.mat.shading == SHADING_GOURAUD) ? "Gouraud" : "Blinn-Phong";

            // Mostra em que estado da maquina de physics.h o objeto
            // observado esta: util para conferir na apresentacao que o dado
            // TOMBA e a bola ROLA.
            if (ti.grabbable)
            {
                switch (ti.body.motion)
                {
                    case MOTION_REST:   motion_str = " | REST";   break;
                    case MOTION_FALL:   motion_str = " | FALL";   break;
                    case MOTION_TIP:    motion_str = " | TIP";    break;
                    case MOTION_SETTLE: motion_str = " | SETTLE"; break;
                    case MOTION_ROLL:   motion_str = " | ROLL";   break;
                    default:            motion_str = " | ?";      break;
                }
            }
        }

        snprintf(buffer, sizeof(buffer),
                 "[Look-At: %s | %s%s] Dist: %.2f | Theta: %.2f Phi: %.2f | [C] 1aP [V] Alvo",
                 target_name, shading_str, motion_str, g_Camera.lookat_distance,
                 g_Camera.lookat_theta, g_Camera.lookat_phi);
    }

    TextRendering_PrintString(window, buffer, -1.0f+pad/10, -1.0f+2*pad/10, 1.0f);
}

// Escrevemos na tela qual matriz de projeção está sendo utilizada.
void TextRendering_ShowProjection(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    if ( g_UsePerspectiveProjection )
        TextRendering_PrintString(window, "Perspective", 1.0f-13*charwidth, -1.0f+2*lineheight/10, 1.0f);
    else
        TextRendering_PrintString(window, "Orthographic", 1.0f-13*charwidth, -1.0f+2*lineheight/10, 1.0f);
}

// Escrevemos na tela o número de quadros renderizados por segundo (frames per
// second).
void TextRendering_ShowFramesPerSecond(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    // Variáveis estáticas (static) mantém seus valores entre chamadas
    // subsequentes da função!
    static float old_seconds = (float)glfwGetTime();
    static int   ellapsed_frames = 0;
    static char  buffer[20] = "?? fps";
    static int   numchars = 7;

    ellapsed_frames += 1;

    // Recuperamos o número de segundos que passou desde a execução do programa
    float seconds = (float)glfwGetTime();

    // Número de segundos desde o último cálculo do fps
    float ellapsed_seconds = seconds - old_seconds;

    if ( ellapsed_seconds > 1.0f )
    {
        numchars = snprintf(buffer, 20, "%.2f fps", ellapsed_frames / ellapsed_seconds);
    
        old_seconds = seconds;
        ellapsed_frames = 0;
    }

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    TextRendering_PrintString(window, buffer, 1.0f-(numchars + 1)*charwidth, 1.0f-lineheight, 1.0f);
}

// Função para debugging: imprime no terminal todas informações de um modelo
// geométrico carregado de um arquivo ".obj".
// Veja: https://github.com/syoyo/tinyobjloader/blob/22883def8db9ef1f3ffb9b404318e7dd25fdbb51/loader_example.cc#L98
void PrintObjModelInfo(ObjModel* model)
{
  const tinyobj::attrib_t                & attrib    = model->attrib;
  const std::vector<tinyobj::shape_t>    & shapes    = model->shapes;
  const std::vector<tinyobj::material_t> & materials = model->materials;

  printf("# of vertices  : %d\n", (int)(attrib.vertices.size() / 3));
  printf("# of normals   : %d\n", (int)(attrib.normals.size() / 3));
  printf("# of texcoords : %d\n", (int)(attrib.texcoords.size() / 2));
  printf("# of shapes    : %d\n", (int)shapes.size());
  printf("# of materials : %d\n", (int)materials.size());

  for (size_t v = 0; v < attrib.vertices.size() / 3; v++) {
    printf("  v[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.vertices[3 * v + 0]),
           static_cast<const double>(attrib.vertices[3 * v + 1]),
           static_cast<const double>(attrib.vertices[3 * v + 2]));
  }

  for (size_t v = 0; v < attrib.normals.size() / 3; v++) {
    printf("  n[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.normals[3 * v + 0]),
           static_cast<const double>(attrib.normals[3 * v + 1]),
           static_cast<const double>(attrib.normals[3 * v + 2]));
  }

  for (size_t v = 0; v < attrib.texcoords.size() / 2; v++) {
    printf("  uv[%ld] = (%f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.texcoords[2 * v + 0]),
           static_cast<const double>(attrib.texcoords[2 * v + 1]));
  }

  // For each shape
  for (size_t i = 0; i < shapes.size(); i++) {
    printf("shape[%ld].name = %s\n", static_cast<long>(i),
           shapes[i].name.c_str());
    printf("Size of shape[%ld].indices: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.indices.size()));

    size_t index_offset = 0;

    assert(shapes[i].mesh.num_face_vertices.size() ==
           shapes[i].mesh.material_ids.size());

    printf("shape[%ld].num_faces: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.num_face_vertices.size()));

    // For each face
    for (size_t f = 0; f < shapes[i].mesh.num_face_vertices.size(); f++) {
      size_t fnum = shapes[i].mesh.num_face_vertices[f];

      printf("  face[%ld].fnum = %ld\n", static_cast<long>(f),
             static_cast<unsigned long>(fnum));

      // For each vertex in the face
      for (size_t v = 0; v < fnum; v++) {
        tinyobj::index_t idx = shapes[i].mesh.indices[index_offset + v];
        printf("    face[%ld].v[%ld].idx = %d/%d/%d\n", static_cast<long>(f),
               static_cast<long>(v), idx.vertex_index, idx.normal_index,
               idx.texcoord_index);
      }

      printf("  face[%ld].material_id = %d\n", static_cast<long>(f),
             shapes[i].mesh.material_ids[f]);

      index_offset += fnum;
    }

    printf("shape[%ld].num_tags: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.tags.size()));
    for (size_t t = 0; t < shapes[i].mesh.tags.size(); t++) {
      printf("  tag[%ld] = %s ", static_cast<long>(t),
             shapes[i].mesh.tags[t].name.c_str());
      printf(" ints: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].intValues.size(); ++j) {
        printf("%ld", static_cast<long>(shapes[i].mesh.tags[t].intValues[j]));
        if (j < (shapes[i].mesh.tags[t].intValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");

      printf(" floats: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].floatValues.size(); ++j) {
        printf("%f", static_cast<const double>(
                         shapes[i].mesh.tags[t].floatValues[j]));
        if (j < (shapes[i].mesh.tags[t].floatValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");

      printf(" strings: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].stringValues.size(); ++j) {
        printf("%s", shapes[i].mesh.tags[t].stringValues[j].c_str());
        if (j < (shapes[i].mesh.tags[t].stringValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");
      printf("\n");
    }
  }

  for (size_t i = 0; i < materials.size(); i++) {
    printf("material[%ld].name = %s\n", static_cast<long>(i),
           materials[i].name.c_str());
    printf("  material.Ka = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].ambient[0]),
           static_cast<const double>(materials[i].ambient[1]),
           static_cast<const double>(materials[i].ambient[2]));
    printf("  material.Kd = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].diffuse[0]),
           static_cast<const double>(materials[i].diffuse[1]),
           static_cast<const double>(materials[i].diffuse[2]));
    printf("  material.Ks = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].specular[0]),
           static_cast<const double>(materials[i].specular[1]),
           static_cast<const double>(materials[i].specular[2]));
    printf("  material.Tr = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].transmittance[0]),
           static_cast<const double>(materials[i].transmittance[1]),
           static_cast<const double>(materials[i].transmittance[2]));
    printf("  material.Ke = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].emission[0]),
           static_cast<const double>(materials[i].emission[1]),
           static_cast<const double>(materials[i].emission[2]));
    printf("  material.Ns = %f\n",
           static_cast<const double>(materials[i].shininess));
    printf("  material.Ni = %f\n", static_cast<const double>(materials[i].ior));
    printf("  material.dissolve = %f\n",
           static_cast<const double>(materials[i].dissolve));
    printf("  material.illum = %d\n", materials[i].illum);
    printf("  material.map_Ka = %s\n", materials[i].ambient_texname.c_str());
    printf("  material.map_Kd = %s\n", materials[i].diffuse_texname.c_str());
    printf("  material.map_Ks = %s\n", materials[i].specular_texname.c_str());
    printf("  material.map_Ns = %s\n",
           materials[i].specular_highlight_texname.c_str());
    printf("  material.map_bump = %s\n", materials[i].bump_texname.c_str());
    printf("  material.map_d = %s\n", materials[i].alpha_texname.c_str());
    printf("  material.disp = %s\n", materials[i].displacement_texname.c_str());
    printf("  <<PBR>>\n");
    printf("  material.Pr     = %f\n", materials[i].roughness);
    printf("  material.Pm     = %f\n", materials[i].metallic);
    printf("  material.Ps     = %f\n", materials[i].sheen);
    printf("  material.Pc     = %f\n", materials[i].clearcoat_thickness);
    printf("  material.Pcr    = %f\n", materials[i].clearcoat_thickness);
    printf("  material.aniso  = %f\n", materials[i].anisotropy);
    printf("  material.anisor = %f\n", materials[i].anisotropy_rotation);
    printf("  material.map_Ke = %s\n", materials[i].emissive_texname.c_str());
    printf("  material.map_Pr = %s\n", materials[i].roughness_texname.c_str());
    printf("  material.map_Pm = %s\n", materials[i].metallic_texname.c_str());
    printf("  material.map_Ps = %s\n", materials[i].sheen_texname.c_str());
    printf("  material.norm   = %s\n", materials[i].normal_texname.c_str());
    std::map<std::string, std::string>::const_iterator it(
        materials[i].unknown_parameter.begin());
    std::map<std::string, std::string>::const_iterator itEnd(
        materials[i].unknown_parameter.end());

    for (; it != itEnd; it++) {
      printf("  material.%s = %s\n", it->first.c_str(), it->second.c_str());
    }
    printf("\n");
  }
}

// set makeprg=cd\ ..\ &&\ make\ run\ >/dev/null
// vim: set spell spelllang=pt_br :
