// NCN5130 register dump over USB. Wiring: XIAO on USB only, GND to BCU GND,
// D6 -> BCU pin 5 (RXD), BCU pin 6 (TXD) -> D7, BCU pin 1 left free.
// D6 is GPIO16 = UART0 TX, so every XIAO reset sends the ROM boot log into the NCN.
// Serial commands: r = read, d = write AnaCtrl0/1 reset defaults, u = U_Reset.req
#include <Arduino.h>

HardwareSerial knxPort(1);

static int readByte(uint32_t timeoutMs) {
	const uint32_t start = millis();
	while (millis() - start < timeoutMs) {
		if (knxPort.available()) return knxPort.read();
	}
	return -1;
}

static void drain(void) {
	delay(20);
	while (knxPort.available()) {
		Serial.print("  (stray 0x");
		Serial.print(knxPort.read(), HEX);
		Serial.println(")");
	}
}

static void printHex(int v) {
	if (v < 0) { Serial.print("--"); return; }
	if (v < 0x10) Serial.print('0');
	Serial.print(v, HEX);
}

static void dump(const char* why) {
	drain();
	Serial.print("t=");
	Serial.print(millis());
	Serial.print(" ms  ");
	Serial.print(why);
	const uint8_t regs[] = { 0, 1, 2, 3, 5 };
	for (uint8_t i = 0; i < sizeof(regs); i++) {
		knxPort.write((uint8_t)(0x38 | regs[i]));
		Serial.print("  r");
		Serial.print(regs[i]);
		Serial.print("=");
		printHex(readByte(50));
	}
	knxPort.write((uint8_t)0x0D);      // U_SystemStat.req -> 0x4B + status
	Serial.print("  sys=");
	printHex(readByte(50));
	Serial.print("/");
	printHex(readByte(50));
	Serial.println();
}

void setup() {
	Serial.begin(115200);
	Serial.setTxTimeoutMs(0);
	while (!Serial && millis() < 3000) {}
	knxPort.begin(19200, SERIAL_8E1, D7, D6);
	delay(200);
	Serial.println("=== RegDump boot ===");
	dump("boot");
}

void loop() {
	static uint32_t ts_last = 0;
	if (millis() - ts_last >= 3000) {
		ts_last = millis();
		dump("poll");
	}
	if (!Serial.available()) return;
	const char c = Serial.read();
	if (c == 'r') dump("read");
	else if (c == 'd') {
		knxPort.write((uint8_t)0x29); knxPort.write((uint8_t)0x74);   // AnaCtrl0 reset value
		knxPort.write((uint8_t)0x2A); knxPort.write((uint8_t)0x60);   // AnaCtrl1 reset value
		dump("after defaults");
	}
	else if (c == 'u') {
		knxPort.write((uint8_t)0x01);                                  // U_Reset.req
		Serial.print("reset ind=");
		printHex(readByte(200));
		Serial.println();
		dump("after U_Reset");
	}
}
