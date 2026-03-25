#include "WeatherStation.h"
#include <json/json.hpp>

#include <chrono>
#include <iostream>

WeatherStation::WeatherStation(const std::string& url)
	: m_Url(url), m_Running(false) {
}

WeatherStation::~WeatherStation() {
	Destroy();
}

void WeatherStation::Init() {
	m_Running = true;
	m_Thread = std::thread(&WeatherStation::FetchData, this);
}

void WeatherStation::Destroy() {
	{
		std::lock_guard<std::mutex> lock(m_ConditionMutex);
		m_Running = false;
	}

	m_Condition.notify_all();
	if (m_Thread.joinable()) {
		m_Thread.join();
	}
}

void WeatherStation::FetchData() {
	while (true) {
		try {
			auto response = cpr::Get(cpr::Url{ m_Url });
			if (response.status_code == 200) {
				auto jsonData = nlohmann::json::parse(response.text);

				std::vector<WeatherData> newData;
				for (const auto& entry : jsonData) {
					newData.emplace_back(
						entry["id"].get<int>(),
						std::stof(entry["temperature"].get<std::string>()),
						std::stof(entry["humidity"].get<std::string>()),
						std::stof(entry["pressure"].get<std::string>()),
						entry["time"].get<std::string>()
					);
				}

				{
					std::lock_guard<std::mutex> lock(m_Mutex);
					m_DataBuffer = std::move(newData);
					m_HasNewData.store(true);
				}
			}
			else {
				std::cerr << "Failed to fetch data. HTTP Status: " << response.status_code << std::endl;
			}
		}
		catch (const std::exception& e) {
			std::cerr << "Error fetching data: " << e.what() << std::endl;
		}
		//std::chrono::minutes(1)
		std::unique_lock<std::mutex> lock(m_ConditionMutex);
		if (m_Condition.wait_for(lock, std::chrono::seconds(5),
			[this]() { return !m_Running || m_ImmediateRequest.load(); })) {

			if (!m_Running) {
				lock.unlock();
				break;
			}

			if (m_ImmediateRequest.exchange(false)) {
				continue;
			}
		}
	}
}

const std::vector<WeatherData>& WeatherStation::GetData() {
	std::lock_guard<std::mutex> lock(m_Mutex);
	return m_DataBuffer;
}

bool WeatherStation::HasNewData()
{
	return m_HasNewData.exchange(false);
}

void WeatherStation::Refresh()
{
	{
		std::lock_guard<std::mutex> lock(m_ConditionMutex);
		if (!m_Running) return;
		m_ImmediateRequest = true;
	}
	m_Condition.notify_all();
}
