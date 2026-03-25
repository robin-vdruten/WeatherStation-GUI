#include "Core/Application.h"

#include "WeatherLayer.h"

int main()
{
	Core::ApplicationSpecification appSpec;
	appSpec.Name = "WeatherStation";
	appSpec.WindowSpec.Width = 1920;
	appSpec.WindowSpec.Height = 1080;

	Core::Application application(appSpec);
	application.PushLayer<WeatherLayer>();
	application.Run();
}
