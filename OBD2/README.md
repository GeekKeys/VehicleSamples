# OBD-II Mode PID Decoder (C++ / Visual Studio)

이 프로젝트는 **OBD-II Mode 01 PID(0x00 ~ 0xA0)** 응답 데이터를 해석하는 C++ 예제입니다.  
Visual Studio 프로젝트(.sln, .vcxproj)가 포함되어 있어 Windows 환경에서 바로 빌드할 수 있습니다.

---

## 📌 Features
- **Mode 01 PID 전체 확장 (0x00 ~ 0xA0)**  
  - RPM, 속도, 냉각수 온도, 엔진 부하 등 주요 PID는 공식 수식을 이용한 단위 변환 포함  
  - 나머지는 `special_decode()`로 raw 또는 비트필드 해석
- **특수 비트필드 파싱 지원**
  - PID 0x01 (Monitor status since DTCs cleared)  
  - PID 0x03 (Fuel system status)  
  - PID 0x1C (OBD standard) 등
- Visual Studio 2022(v143) 기준 프로젝트 템플릿 제공
- 샘플 코드 (`obd_mode01_vc.cpp`) 포함

---

## 📂 Project Structure
OBDMode01_FullPID_Project/
├── OBDMode01.sln # Visual Studio Solution
├── OBDMode01.vcxproj # Visual Studio Project
└── src/
├── pid_table.h # PID 테이블 + special_decode()
└── obd_mode01_vc.cpp # 샘플 실행 코드

yaml
코드 복사

---

## 🔨 Build & Run
1. ZIP 파일을 다운로드 후 압축 해제
2. Visual Studio에서 `OBDMode01.sln` 열기
3. **Debug | x64** 구성 선택
4. 빌드 후 실행

---

## ▶️ Example Output
OBD-II Mode  - Full PID Table Demo

RPM decode: 2000 rpm
Speed decode: 100 km/h


---

## 📜 References
- [Wikipedia: OBD-II PIDs](https://en.wikipedia.org/wiki/OBD-II_PIDs#Mode_01)
- SAE J1979: E/E Diagnostic Test Modes

---