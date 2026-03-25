#pragma once

#include <thread>
#include <atomic>
#include <vector>
#include <mutex>
#include <string>

#ifdef APIENTRY
#undef APIENTRY // TODO : Find better solution
#endif
#include <cpr/cpr.h>


struct WeatherData {
	int Id;
	float Temperature;
	float Humidity;
	float Pressure;
	std::chrono::system_clock::time_point Time;

	WeatherData(int id, float temperature, float humidity, float pressure, const std::string& timeStr)
		: Id(id), Temperature(temperature), Humidity(humidity), Pressure(pressure) {
		std::tm tm = {};
		std::istringstream ss(timeStr);
		ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
		Time = std::chrono::system_clock::from_time_t(std::mktime(&tm));
	}
};

class WeatherStation {
public:
	WeatherStation(const std::string& url);
	~WeatherStation();

	void Init();
	void Destroy();
	const std::vector<WeatherData>& GetData();

	bool HasNewData();

	void Refresh();
private:
	void FetchData();
private:
	std::string m_Url;
	std::atomic<bool> m_Running;
	std::thread m_Thread;

	std::vector<WeatherData> m_DataBuffer;
	std::mutex m_Mutex;
	std::atomic<bool> m_HasNewData = false;

	std::condition_variable m_Condition;
	std::mutex m_ConditionMutex;

	std::atomic<bool> m_ImmediateRequest = false;
};