#include "WeatherLayer.h"

#include "Core/Application.h"

#include "Core/Renderer/Renderer.h"
#include "Core/Renderer/Shader.h"

#include <imgui.h>
#include <implot.h>

#include <glm/glm.hpp>

#include <cmath>

#include "GameLayer.h"


WeatherLayer::WeatherLayer()
	: m_WeatherStation("http://localhost/weerstation-API/get.php")
{
	m_WeatherStation.Init();

	Core::Application::Get().GetSpecification().UseDockspace = true;
}

WeatherLayer::~WeatherLayer()
{
	m_WeatherStation.Destroy();	
}

void WeatherLayer::OnUpdate(float ts) {
	if (m_WeatherStation.HasNewData()) {
		const auto& data = m_WeatherStation.GetData();

		m_Times.clear();
		m_Temperatures.clear();
		m_Humidities.clear();
		m_Pressures.clear();

		m_Times.reserve(data.size());
		m_Temperatures.reserve(data.size());
		m_Humidities.reserve(data.size());
		m_Pressures.reserve(data.size());

		for (const auto& entry : data) {
			m_Times.push_back(std::chrono::duration<double>(
				entry.Time.time_since_epoch()
			).count());
			m_Temperatures.push_back((double)(entry.Temperature));
			m_Humidities.push_back((double)(entry.Humidity));
			m_Pressures.push_back((double)(entry.Pressure));
		}
	}
}
void WeatherLayer::OnRender()
{
	ImGui::Begin("Weather Data");

	if (!m_Times.empty()) {
		ImVec2 contentRegion = ImGui::GetContentRegionAvail();
		if (ImPlot::BeginPlot("Weather Data", contentRegion)) {
			ImPlot::SetupAxis(ImAxis_X1, "Time");
			ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Time);
			ImPlot::SetupAxis(ImAxis_Y1, "Values");
			ImPlot::SetupAxisFormat(ImAxis_X1, "%Y-%m-%d\n%H:%M:%S");

			ImPlot::PushStyleVar(ImPlotStyleVar_LineWeight, 4.0f);
			ImPlot::PlotLine("Temperature (C)", m_Times.data(), m_Temperatures.data(), (int)m_Temperatures.size());
			ImPlot::PlotLine("Humidity (%)", m_Times.data(), m_Humidities.data(), (int)m_Humidities.size());
			ImPlot::PlotLine("Pressure (hPa)", m_Times.data(), m_Pressures.data(), (int)m_Pressures.size());
			ImPlot::PopStyleVar();

			ImPlot::EndPlot();
		}
	}
	else {
		ImGui::TextUnformatted("No weather data available.");
	}

	ImGui::End();

	ImGuiIO& io = ImGui::GetIO();

	ImGui::Begin("Performance");
	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
	ImGui::Spacing();

	if (ImGui::Button("Refresh Now")) {
		m_WeatherStation.Refresh();
	}

	ImGui::Spacing();


	/*if (ImGui::Button("Switch to SOMETHING"))
	{
		TransitionTo<GameLayer>();
	}*/

	ImGui::End();
}
