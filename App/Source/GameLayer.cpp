#include "GameLayer.h"
#include "Core/Application.h"
#include "Core/Renderer/Renderer.h"
#include "Core/Renderer/Shader.h"

#include <imgui.h>
#include <glm/glm.hpp>
#include <cmath>
#include "WeatherLayer.h"

GameLayer::GameLayer()
{
	m_Shader = Renderer::Shader::Create("shader", "Shaders/Vertex.glsl", "Shaders/Game.glsl");
	m_BufferAShader = Renderer::Shader::Create("bufferA", "Shaders/Vertex.glsl", "Shaders/BufferA.glsl");

	glCreateVertexArrays(1, &m_VertexArray);
	glCreateBuffers(1, &m_VertexBuffer);

	struct Vertex
	{
		glm::vec2 Position;
		glm::vec2 TexCoord;
	};

	// Full-screen (well, over-sized) triangle for screenspace rendering
	Vertex vertices[] = {
		{ {-1.0f, -1.0f }, { 0.0f, 0.0f } },
		{ { 3.0f, -1.0f }, { 2.0f, 0.0f } },
		{ {-1.0f,  3.0f }, { 0.0f, 2.0f } }
	};

	glNamedBufferData(m_VertexBuffer, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexArrayVertexBuffer(m_VertexArray, 0, m_VertexBuffer, 0, sizeof(Vertex));

	glEnableVertexArrayAttrib(m_VertexArray, 0);
	glEnableVertexArrayAttrib(m_VertexArray, 1);

	glVertexArrayAttribFormat(m_VertexArray, 0, 2, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsetof(Vertex, Position)));
	glVertexArrayAttribFormat(m_VertexArray, 1, 2, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsetof(Vertex, TexCoord)));

	glVertexArrayAttribBinding(m_VertexArray, 0, 0);
	glVertexArrayAttribBinding(m_VertexArray, 1, 0);

	m_BufferATexture = Renderer::CreateTexture(14, 14);
	m_BufferAFramebuffer = Renderer::CreateFramebufferWithTexture(m_BufferATexture);
	m_BufferATexturePrev = Renderer::CreateTexture(14, 14);

	glGenTextures(1, &m_KeyboardText);
	glBindTexture(GL_TEXTURE_2D, m_KeyboardText);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, 512, 1, 0, GL_RED, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	Core::Application::Get().GetSpecification().UseDockspace = false;
}

GameLayer::~GameLayer()
{
	glDeleteVertexArrays(1, &m_VertexArray);
	glDeleteBuffers(1, &m_VertexBuffer);

	if (m_BufferAFramebuffer.Handle != 0)
		glDeleteFramebuffers(1, &m_BufferAFramebuffer.Handle);
	if (m_BufferATexture.Handle != 0)
		glDeleteTextures(1, &m_BufferATexture.Handle);
	if (m_BufferATexturePrev.Handle != 0)
		glDeleteTextures(1, &m_BufferATexturePrev.Handle);
	if (m_KeyboardText)
		glDeleteTextures(1, &m_KeyboardText);
}

void GameLayer::OnUpdate(float ts)
{
	if (glfwGetKey(Core::Application::Get().GetWindow()->GetHandle(), GLFW_KEY_ESCAPE) == GLFW_PRESS)
		TransitionTo<WeatherLayer>();
	
}

void GameLayer::OnRender()
{
	glClearColor(1.f, 1.f, 1.f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	ImGuiIO& io = ImGui::GetIO();

	float keyData[512] = { 0.0f };
	auto win = Core::Application::Get().GetWindow()->GetHandle();
	keyData[GLFW_KEY_LEFT] = (glfwGetKey(win, GLFW_KEY_LEFT) == GLFW_PRESS) ? 1.0f : 0.0f;
	keyData[GLFW_KEY_RIGHT] = (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS) ? 1.0f : 0.0f;
	keyData[GLFW_KEY_SPACE] = (glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS) ? 1.0f : 0.0f;

	glBindTexture(GL_TEXTURE_2D, m_KeyboardText);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 512, 1, GL_RED, GL_FLOAT, keyData);

	{
		m_BufferAShader->Bind();

		glUniform1f(0, Core::Application::GetTime());
		glUniform2f(1, 14.0f, 14.0f);
		glUniform1f(2, 1.0f / io.Framerate);
		glUniform1i(3, m_FrameCount);
		glUniform4f(4, 0.0f, 0.0f, 0.0f, 0.0f);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, m_BufferATexturePrev.Handle);
		glUniform1i(5, 0);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, m_KeyboardText);
		glUniform1i(6, 1);

		glViewport(0, 0, 14, 14);
		glBindFramebuffer(GL_FRAMEBUFFER, m_BufferAFramebuffer.Handle);
		glBindVertexArray(m_VertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 3);

		glCopyImageSubData(
			m_BufferATexture.Handle, GL_TEXTURE_2D, 0, 0, 0, 0,
			m_BufferATexturePrev.Handle, GL_TEXTURE_2D, 0, 0, 0, 0,
			14, 14, 1
		);
	}

	{
		glm::vec2 framebufferSize = Core::Application::Get().GetFramebufferSize();
		int fbw = static_cast<int>(framebufferSize.x);
		int fbh = static_cast<int>(framebufferSize.y);

		m_Shader->Bind();

		glUniform1f(0, Core::Application::GetTime());
		glUniform2f(1, static_cast<float>(fbw), static_cast<float>(fbh));

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, m_BufferATexture.Handle);
		glUniform1i(2, 0);


		glViewport(0, 0, static_cast<GLsizei>(framebufferSize.x), static_cast<GLsizei>(framebufferSize.y));

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glBindVertexArray(m_VertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}

	m_FrameCount++;

	ImGui::SetNextWindowSize(ImVec2(400.0f, 60.0f), ImGuiCond_Always);

	ImVec2 windowPos = ImGui::GetMainViewport()->Pos;
	ImGui::SetNextWindowPos(ImVec2(windowPos.x + io.DisplaySize.x - 410.0f, windowPos.y + 10.0f), ImGuiCond_Always);

	ImGui::Begin("Performance ##Game", nullptr,
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNavInputs);

	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
	if (ImGui::Button("Switch to AppLayer")) {
		TransitionTo<WeatherLayer>();
	}
	ImGui::End();
}