#include <Arduino.h>
#include <WiFi.h>
#include "display.h"
#include "font.h"


TaskHandle_t displayTaskHandle = NULL;
static TaskHandle_t wifiWaitDisplayTaskHandle = NULL;

void showTextOnMatrix(String text)
{
	if (text.length() == 0)
		return;
	int totalWidth = text.length() * 6; // 5px char + 1px space
	for (int offset = 16; offset > -totalWidth; offset--)
	{
		clearMatrix16x8();
		int x = offset;
		for (size_t i = 0; i < text.length(); i++)
		{
			drawChar16x8(x, text[i]);
			x += 6;
		}
		delay(100); // speed
		mx.update();
	}
}

void wifiWaitDisplayTask(void *pvParameters) {
	while (WiFi.status() != WL_CONNECTED) {
		showTextOnMatrix("Waiting for WiFi...");
		vTaskDelay(1000 / portTICK_PERIOD_MS); // Adjust delay for smooth scrolling
	}
	vTaskDelete(NULL); // Delete self when WiFi connects
}

void startWiFiWaitDisplay() {
	if (wifiWaitDisplayTaskHandle == NULL) {
		xTaskCreate(
			wifiWaitDisplayTask,
			"WiFiWaitDisplay",
			2048,
			NULL,
			1,
			&wifiWaitDisplayTaskHandle
		);
	}
}

void stopWiFiWaitDisplay() {
	if (wifiWaitDisplayTaskHandle != NULL) {
		vTaskDelete(wifiWaitDisplayTaskHandle);
		wifiWaitDisplayTaskHandle = NULL;
	}
}

void scrollIpOnce(String ipStr)
{
	int totalWidth = ipStr.length() * 6; // 5px char + 1px space
	for (int offset = 16; offset > -totalWidth; offset--)
	{
		clearMatrix16x8();
		int x = offset;
		for (size_t i = 0; i < ipStr.length(); i++)
		{
			drawChar16x8(x, ipStr[i]);
			x += 6;
		}
		delay(100); // speed
		mx.update();
	}
}

void showIpOnMatrix()
{
	if (WiFi.isConnected())
	{
		String ipStr = WiFi.localIP().toString();
		scrollIpOnce(ipStr);
	}
	else
	{
		clearMatrix16x8();
	}
}