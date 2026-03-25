#pragma once

#include <stdint.h>
#include <vector>

#include "Core/Layer.h"
#include "Core/Renderer/Renderer.h"
#include "Core/Renderer/Shader.h"

class GameLayer : public Core::Layer
{
public:
	GameLayer();
	virtual ~GameLayer();

	virtual void OnUpdate(float ts) override;
	virtual void OnRender() override;
private:
	std::shared_ptr<Renderer::Shader> m_Shader;
	std::shared_ptr<Renderer::Shader> m_BufferAShader;

	uint32_t m_VertexArray = 0;
	uint32_t m_VertexBuffer = 0;

	Renderer::Texture m_RenderTexture = {};
	Renderer::Framebuffer m_Framebuffer = {};

	Renderer::Texture m_BufferATexture = {};
	Renderer::Framebuffer m_BufferAFramebuffer = {};
	Renderer::Texture m_BufferATexturePrev = {};

	GLuint m_KeyboardText;

	int m_FrameCount = 0;
};
