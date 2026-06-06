// main.cpp

#include <bolero.hpp>
#include "passes/opaque.hpp"  // light pass
// #include "passes/dir_shadow.hpp"
// #include "passes/spot_shadow.hpp"
// #include "passes/point_shadow.hpp"
#include "passes/ibl_setup.hpp"
#include "passes/irradiance.hpp"
#include "passes/prefilter.hpp"
#include "passes/brdf_lut.hpp"
#include "passes/post.hpp"
// #include "passes/ui.hpp"
#include "ui.hpp"
#include "core/render_context.hpp"
#include <filesystem>

#include <iostream>

namespace blrc = blr::core;
namespace blra = blr::app;

// Force GPU usage
#ifdef _WIN32
    extern "C"
    {
        __declspec(dllexport) uint32_t NvOptimusEnablement = 1;
        
        __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
    }
#endif

#define XSTR(s) STR(s)
#define STR(s) #s

#ifdef SANDBOX_ROOT_DIR
    const std::string ROOT_DIR = XSTR(SANDBOX_ROOT_DIR);
#else
    const std::string ROOT_DIR = "";
#endif

constexpr int         DEFAULT_WINDOW_WIDTH  = 1280;
constexpr int         DEFAULT_WINDOW_HEIGHT = 720;
constexpr const char* DEFAULT_WINDOW_TITLE  = "Bolero: Renderer";

float deltaTime = 0.0f;	
float lastFrame = 0.0f;


int main()
{
    std::filesystem::current_path("..");

    blra::Input input;
    blra::Window window(DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT, DEFAULT_WINDOW_TITLE, input);
    window.AddResizeCallback([](uint32_t w, uint32_t h) {
            glViewport(0, 0, w, h);
        });
    
    blr::utils::PrintSystemInfo();

    blrc::Camera cam;
    cam.SetPitch(0.0);
    cam.SetYaw(0.0);
    cam.SetAspect((float)window.GetWidth() / (float)window.GetHeight());
    window.AddResizeCallback([&cam](uint32_t w, uint32_t h) {
            cam.SetAspect((float)w / (float)h);
        });
    input.AddMouseScrollCallback([&cam](double xOffset, double yOffset) {
            cam.OnScroll(yOffset);
        });
    input.AddMouseButtonCallback([&input, &cam](int button, int action, int mods) {
                if (button == blra::Input::MOUSE_BUTTON_MIDDLE)
                {
                    if (action == blra::Input::ACTION_PRESS)
                    {
                        cam.BeginDrag(glm::vec2(input.GetMouseX(), input.GetMouseY()), input.IsKeyDown(blra::Input::KEY_L_SHIFT));
                    }
                    else if (action == blra::Input::ACTION_RELEASE)
                    {
                        cam.EndDrag();
                    }
                }
            });

    
    blrc::AssetManager assetManager(ROOT_DIR);
    blrc::Scene        scene;
    scene.SetCam(&cam);
    
    // Model
    auto opaqueShader = assetManager.CreateShader(std::filesystem::path("src/multiscatterIBL.glsl"));
    auto model_squaresAndthings = assetManager.CreateModel(std::filesystem::path("src/material_param_space.gltf"), opaqueShader);
    blrc::Transform transform;
    scene.AddEntity(model_squaresAndthings, transform);

    // Directional light
    blrc::DirLight sun;
    sun.direction  = blrc::EulToDir({ -45.0f, 45.0f, 0.0f });
    sun.base.color = blrc::vec3(1.0f, 1.0f, 0.95f);
    sun.base.power = 0.0;
    scene.AddLight(sun);

    // Spot light
    blrc::SpotLight spotLight;
    spotLight.position   = blrc::vec3(0.0f, 10.0f, 0.0f);
    spotLight.direction  = blrc::EulToDir({ -90.0f, 0.0f, 0.0f });
    spotLight.base.color = blrc::vec3(1.0f, 1.0f, 1.0f);
    spotLight.base.power = 0.0f;
    spotLight.length     = 50.0f;
    spotLight.innerCos   = std::cos(blrc::DegToRad(12.5f)); 
    spotLight.outerCos   = std::cos(blrc::DegToRad(17.5f));
    scene.AddLight(spotLight);

    // Point light
    blrc::PointLight pointLight1;
    pointLight1.position   = blrc::vec3(10.0f, 10.0f, 10.0f);
    pointLight1.base.color = blrc::vec3(1.0f, 1.0f, 1.0f);
    pointLight1.range      = 40.0f;
    pointLight1.base.power = 0.0f;
    scene.AddLight(pointLight1);
        
    blrc::PointLight pointLight2;
    pointLight2.position   = blrc::vec3(-10.0f, 10.0f, 10.0f);
    pointLight2.base.color = blrc::vec3(1.0f, 1.0f, 1.0f);
    pointLight2.range      = 40.0f;
    pointLight2.base.power = 0.0f;
    scene.AddLight(pointLight2);
    
    blrc::PointLight pointLight3;
    pointLight3.position   = blrc::vec3(10.0f, -10.0f, 10.0f);
    pointLight3.base.color = blrc::vec3(1.0f, 1.0f, 1.0f);
    pointLight3.range      = 40.0f;
    pointLight3.base.power = 0.0f;
    scene.AddLight(pointLight3);
    
    blrc::PointLight pointLight4;
    pointLight4.position   = blrc::vec3(-10.0f, -10.0f, 10.0f);
    pointLight4.base.color = blrc::vec3(1.0f, 1.0f, 1.0f);
    pointLight4.range      = 40.0f;
    pointLight4.base.power = 0.0f;
    scene.AddLight(pointLight4);

    blrc::Renderer::Init();
    blrc::RenderPipeline agueraMultiscatter;

    window.AddResizeCallback([&agueraMultiscatter](uint32_t w, uint32_t h) {
            agueraMultiscatter.OnResize(w, h);
        });


    // Render pass interface
    blrc::RenderContext renderCtx;

    // IBL Skybox Setup Pass
    auto hdrMap = assetManager.CreateTex("assets/hdri/newman_cafeteria_2k.hdr");
    auto eqToCubeShader = assetManager.CreateShader("assets/shaders/equirect_to_cubemap.glsl");
    blrc::Ref<IBLSetupPass> iblPass = std::make_shared<IBLSetupPass>(eqToCubeShader, hdrMap);
    // Scene Irradiance Pass
    auto convolutionShader = assetManager.CreateShader("assets/shaders/cubemap_convolution.glsl");
    blrc::Ref<IrradiancePass> irradiancePass = std::make_shared<IrradiancePass>(convolutionShader);
    // Environment Map Prefiltering Pass
    auto prefilterShader = assetManager.CreateShader("assets/shaders/prefilter.glsl");
    blrc::Ref<PrefilterPass> prefilterPass = std::make_shared<PrefilterPass>(prefilterShader);
    // BRDF LUT Pre Computation
    auto brdfLutShader = assetManager.CreateShader("assets/shaders/brdf_lut.glsl");
    blrc::Ref<BrdfLutPass> brdfLutPass = std::make_shared<BrdfLutPass>(assetManager, brdfLutShader);
    // Opaque Pass (Skybox, Mesh)
    auto skyboxShader = assetManager.CreateShader("src/skybox.glsl");
    blrc::Ref<OpaquePass> opaquePass = std::make_shared<OpaquePass>(DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT
                                                                   , opaqueShader, skyboxShader);
    // Post Process Pass
    auto postShader = assetManager.CreateShader("src/post_pass.glsl");
    blrc::Ref<PostPass> postPass = std::make_shared<PostPass>(DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT, postShader);
    // UI Pass
    blrc::Ref<UIPass> uiPass = std::make_shared<UIPass>(window.GetNativeWindow(), agueraMultiscatter.GetPasses(), opaqueShader, skyboxShader, postShader);

    // Add Passes to the pipeline
    agueraMultiscatter.AddPass(iblPass);
    agueraMultiscatter.AddPass(irradiancePass);
    agueraMultiscatter.AddPass(prefilterPass);
    agueraMultiscatter.AddPass(brdfLutPass);
    agueraMultiscatter.AddPass(opaquePass);
    agueraMultiscatter.AddPass(postPass);
    agueraMultiscatter.AddPass(uiPass);


    float hotReloadTimer = 0.0;
    while (!window.ShouldClose())
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        hotReloadTimer += deltaTime;
        if (hotReloadTimer > 1.0f)
        {
            assetManager.Update();
            hotReloadTimer = 0.0f;
        }

        window.PollEvents();

        cam.HandleDrag(glm::vec2(input.GetMouseX(), input.GetMouseY()));

        blrc::Renderer::BeginFrame();
        
        scene.Update(deltaTime, true);

        renderCtx.Clear();
        agueraMultiscatter.Execute(scene, renderCtx);  // pass scene

        window.SwapBuffers();
    }

    blrc::Renderer::Shutdown();

    return 0;
}
