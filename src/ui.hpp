// passes/ui.hpp

#pragma once

#include <bolero.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include "core/render_context.hpp"
#include "ui/ui.hpp"

namespace blrc = blr::core;

class UIPass : public blrc::RenderPass
{
public:
    UIPass(GLFWwindow* window, const std::vector<blrc::Ref<blrc::RenderPass>>& passes, blrc::Ref<blrc::Shader> activeShader, blrc::Ref<blrc::Shader> skyboxShader, blrc::Ref<blrc::Shader> postShader)
    : RenderPass("UI Pass")
    , m_window(window)
    , m_passes(passes)
    , m_activeShader(activeShader)
    , m_skyboxShader(skyboxShader)
    , m_postShader(postShader)
    {
    }

    void Init() override
    {
        m_ui.Init(m_window);

        if (m_activeShader)
        {
            m_activeShader->Bind();
            m_activeShader->SetBool("u_IsAguera", m_IsAguera);
        }

        if (m_skyboxShader)
        {
            m_skyboxShader->Bind();
            m_skyboxShader->SetBool("u_IsFurnace", m_IsFurnace);

            m_activeShader->Bind();
            m_activeShader->SetBool("u_IsFurnace", m_IsFurnace);
        }

        if (m_postShader)
        {
            m_postShader->Bind();
            m_postShader->SetBool("u_IsFurnace", m_IsFurnace);
        }
    }

    void Execute(blrc::Scene& scene, blrc::RenderContext& renderCtx) override
    {
        m_ui.BeginFrame();


        m_ui.DrawPipelineStats(scene, m_passes);


        if (ImGui::Begin("Agüera Research Paper"))
        {
            ImGui::Text("Fdez-Agüera Multiple-Scattering");
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::Checkbox("On##Aguera", &m_IsAguera))
            {
                if (m_activeShader)
                {
                    m_activeShader->Bind();
                    m_activeShader->SetBool("u_IsAguera", m_IsAguera);
                }
            }

            ImGui::Text("Furnace Test");
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::Checkbox("On##Furnace", &m_IsFurnace))
            {
                if (m_skyboxShader)
                {
                    m_skyboxShader->Bind();
                    m_skyboxShader->SetBool("u_IsFurnace", m_IsFurnace);

                    m_activeShader->Bind();
                    m_activeShader->SetBool("u_IsFurnace", m_IsFurnace);

                    m_postShader->Bind();
                    m_postShader->SetBool("u_IsFurnace", m_IsFurnace);
                }
            }
        }
        ImGui::End();


        m_ui.EndFrame();
    }

    virtual void OnResize(uint32_t width, uint32_t height) override
    {
    }

    void Shutdown() override
    {
        m_ui.Shutdown();
    }

private:
    blrc::UI m_ui;

    blrc::Ref<blrc::Shader> m_activeShader;
    bool m_IsAguera = true;

    blrc::Ref<blrc::Shader> m_skyboxShader;
    bool m_IsFurnace = false;

    blrc::Ref<blrc::Shader> m_postShader;

    GLFWwindow* m_window;
    const std::vector<blrc::Ref<RenderPass>>& m_passes;
};