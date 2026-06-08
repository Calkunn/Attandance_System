#include <SPI.h>
#include <SD.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>

#define RFID_SS 10
#define RFID_RST 9
#define SD_CS 4

MFRC522 rfid(RFID_SS, RFID_RST);
LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 rtc;

bool rtcReady = false;
bool sdReady = false;


String uidTerakhir = "";

unsigned long waktuScanTerakhir = 0;

#define DEBOUNCE_MS 2000


String getDate(DateTime waktuRtc) {

  char bufferData[11];

  sprintf(bufferData,
          "%02d/%02d/%04d",
          waktuRtc.day(),
          waktuRtc.month(),
          waktuRtc.year());

  return String(bufferData);
}
String getTime(DateTime waktuRtc) {

  char bufferData[9];

  sprintf(bufferData,
          "%02d:%02d:%02d",
          waktuRtc.hour(),
          waktuRtc.minute(),
          waktuRtc.second());

  return String(bufferData);
}
void lcdPrint(String l1,
              String l2 = "") {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(l1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(l2.substring(0, 16));
}


String findName(String uid) {

  if (!sdReady)
    return "";

  digitalWrite(RFID_SS, HIGH);

  rfid.PCD_AntennaOff();

  digitalWrite(SD_CS, LOW);

  File file = SD.open("students.txt");

  if (!file) {

    digitalWrite(SD_CS, HIGH);

    return "";
  }

  String namaMahasiswa = "";

  while (file.available()) {

    String line =
      file.readStringUntil('\n');

    line.trim();

    int comma =
      line.indexOf(',');

    if (comma == -1)
      continue;

    String uidFile =
      line.substring(0, comma);

    String namaFile =
      line.substring(comma + 1);

    uidFile.trim();
    namaFile.trim();

    uidFile.toUpperCase();

    if (uidFile == uid) {

      namaMahasiswa = namaFile;
      break;
    }
  }

  file.close();

  digitalWrite(SD_CS, HIGH);

  return namaMahasiswa;
}


String getLastStatus(String uid) {

  if (!sdReady)
    return "NONE";

  String filename =
    uid + ".txt";

  digitalWrite(RFID_SS, HIGH);

  rfid.PCD_AntennaOff();

  digitalWrite(SD_CS, LOW);

  File file =
    SD.open(filename);

  if (!file) {

    digitalWrite(SD_CS, HIGH);

    return "NONE";
  }

  String barisTerakhir = "";

  while (file.available()) {

    String line =
      file.readStringUntil('\n');

    line.trim();

    if (line.length() > 0) {
      barisTerakhir = line;
    }
  }

  file.close();

  digitalWrite(SD_CS, HIGH);

  barisTerakhir.trim();

  if (barisTerakhir.endsWith("LOGIN")) {
    return "LOGIN";
  }

  if (barisTerakhir.endsWith("LOGOUT")) {
    return "LOGOUT";
  }

  return "NONE";
}

bool writeUserLog(
  String uid,
  String tanggalString,
  String jamString,
  String status
) {

  if (!sdReady)
    return false;

  String filename =
    uid + ".txt";

  digitalWrite(RFID_SS, HIGH);

  rfid.PCD_AntennaOff();

  delay(50);

  digitalWrite(SD_CS, LOW);

  File file =
    SD.open(filename,
            FILE_WRITE);

  if (!file) {

    digitalWrite(SD_CS, HIGH);

    return false;
  }

  file.print(tanggalString);
  file.print(" , ");
  file.print(jamString);
  file.print(" , ");
  file.println(status);

  file.flush();

  delay(20);

  file.close();

  digitalWrite(SD_CS, HIGH);

  return true;
}

void initRFID() {

  digitalWrite(SD_CS, HIGH);

  digitalWrite(RFID_SS, LOW);

  delay(50);

  rfid.PCD_Init();

  delay(50);

  rfid.PCD_AntennaOn();
}


void setup() {

  Serial.begin(9600);
  

  pinMode(RFID_SS, OUTPUT);
  pinMode(SD_CS, OUTPUT);

  digitalWrite(RFID_SS, HIGH);
  digitalWrite(SD_CS, HIGH);

  SPI.begin();

  Wire.begin();

  lcd.init();
  lcd.backlight();

  if (rtc.begin()) {

    rtcReady = true;

  } else {

    rtcReady = false;
  }

  digitalWrite(RFID_SS, HIGH);

  digitalWrite(SD_CS, LOW);

  if (SD.begin(SD_CS)) {

    sdReady = true;

  } else {

    sdReady = false;
  }

  digitalWrite(SD_CS, HIGH);

  initRFID();

  lcdPrint("READY");

  Serial.print("RTC : ");
  if (rtcReady)
    Serial.println("OK");
  else
    Serial.println("FAILED");

  Serial.print("SD : ");
  if (sdReady)
    Serial.println("OK");
  else
    Serial.println("FAILED");

  Serial.println();

  byte version =
    rfid.PCD_ReadRegister(
      MFRC522::VersionReg
    );

  Serial.print("RFID: 0x");
  Serial.println(version, HEX);
  
}







void loop() {

  if (rtcReady) {

    DateTime now =
      rtc.now();

    lcd.setCursor(0, 0);

    lcd.print(getDate(now));
    lcd.print(" ");

    lcd.setCursor(0, 1);

    lcd.print(getTime(now));
    lcd.print(" ");
  }

  digitalWrite(SD_CS, HIGH);

  digitalWrite(RFID_SS, LOW);

  if (!rfid.PICC_IsNewCardPresent())
    return;

  if (!rfid.PICC_ReadCardSerial())
    return;

  String uid = "";

  for (byte i = 0;
       i < rfid.uid.size;
       i++) {

    if (rfid.uid.uidByte[i] < 0x10)
      uid += "0";

    uid +=
      String(
        rfid.uid.uidByte[i],
        HEX
      );
  }

  uid.toUpperCase();

  unsigned long waktuSekarangMs =
    millis();

  if (uid == uidTerakhir &&
      (waktuSekarangMs - waktuScanTerakhir)
      < DEBOUNCE_MS) {

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

    return;
  }

  uidTerakhir = uid;
  waktuScanTerakhir = waktuSekarangMs;

  String tanggalString =
    "00/00/0000";

  String jamString =
    "00:00:00";

  if (rtcReady) {

    DateTime waktuRtc =
      rtc.now();

    tanggalString =
      getDate(waktuRtc);

    jamString =
      getTime(waktuRtc);
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  rfid.PCD_AntennaOff();

  delay(50);

  String namaMahasiswa =
    findName(uid);

  if (namaMahasiswa.length() == 0) {

    lcdPrint("UNKNOWN",
             uid);

    delay(2000);

  } else {

    String statusTerakhir =
      getLastStatus(uid);

    String statusBaru;

    if (statusTerakhir == "LOGIN") {
      statusBaru = "LOGOUT";
    } else {
      statusBaru = "LOGIN";
    }

    bool hasilSimpan =
      writeUserLog(
        uid,
        tanggalString,
        jamString,
        statusBaru
      );

    if (hasilSimpan) {

      lcdPrint(namaMahasiswa,
               statusBaru);

    } else {

      lcdPrint("SD ERROR");
    }

    delay(1000);
  }

  initRFID();
}