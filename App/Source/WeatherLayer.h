#pragma once

#include <stdint.h>
#include <vector>

#include "Core/Layer.h"
#include "Core/Renderer/Renderer.h"
#include "Core/Renderer/Shader.h"

#include "WeatherStation/WeatherStation.h"


class WeatherLayer : public Core::Layer
{
public:
	WeatherLayer();
	virtual ~WeatherLayer();

	virtual void OnUpdate(float ts) override;
	virtual void OnRender() override;
private:
	WeatherStation m_WeatherStation;

	// TODO
	std::vector<double> m_Times;
	std::vector<double> m_Temperatures;
	std::vector<double> m_Humidities;
	std::vector<double> m_Pressures;
};
