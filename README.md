# MÁY CHO ĂN THÔNG MINH CHO THÚ CƯNG

> Đề tài cuối kỳ môn học: Phát triển ứng dụng IoT  
> Giảng viên hướng dẫn: TS. Nguyễn Anh Tuấn  
> Sinh viên thực hiện: Vũ Thanh Tâm - 23001626

## Đặt vấn đề

Trong xã hội hiện đại, nhịp sống bận rộn với công việc, học tập và những chuyến công tác hay lịch trình dài ngày khiến cho nhiều người nuôi thú cưng (chó, mèo) gặp phải nhiều khó khăn trong việc duy trì một chế độ chăm sóc ổn định và khoa học.

* **Thực trạng và khó khăn của người nuôi thú cưng:**
  * Việc cho ăn thủ công thường xuyên bị sai lệch về thời gian và định lượng. Ăn quá nhiều dẫn đến nguy cơ béo phì, tiểu đường; ăn quá ít khiến thú cưng còi cọc, suy dinh dưỡng.
  * Khi vắng nhà cả ngày, chủ nhân hoàn toàn không có phương thức để kiểm tra xem máy đã cho ăn hay chưa, thú cưng có lại gần khu vực ăn hay không.
  * Thức ăn khô đặt ở nơi nóng hoặc ẩm cao dễ bị ẩm mốc, giảm chất lượng, nhưng người nuôi thường không biết điều kiện môi trường nơi đặt máy khi vắng nhà.

* **Hạn chế của các giải pháp trên thị trường:**
  * Các dòng máy tự động giá rẻ thường chỉ dùng cơ chế hẹn giờ cơ học đơn giản, dễ bị kẹt hạt và hoàn toàn thiếu các tính năng giám sát từ xa.
  * Các dòng máy thông minh cao cấp tích hợp camera có giá thành quá đắt đỏ và phụ thuộc hoàn toàn vào hệ thống đám mây của nhà sản xuất.

* **Cảm hứng và động lực thực tế:**
  * Bắt nguồn từ chính trải nghiệm cá nhân — việc nuôi mèo và thấu hiểu sự lo lắng mỗi khi phải để thú cưng ở nhà một mình cả ngày.
  * Định hướng thiết kế và chế tạo một hệ thống máy cho ăn thông minh phân khúc giá rẻ nhưng mang lại hiệu quả cao.

* **Mục tiêu và giải pháp tổng thể của đề tài:**
  * Tự động phân phát thức ăn theo chu kỳ cài đặt được và theo yêu cầu của người dùng.
  * Tích hợp cảm biến siêu âm phát hiện thú cưng tiến lại gần khu vực máy, và cảm biến nhiệt độ - độ ẩm để theo dõi môi trường nơi đặt máy.
  * Kết hợp giao thức MQTT và giao diện Dashboard trực quan trên Node-RED, cho phép người dùng giám sát và điều khiển từ xa một cách thuận tiện từ bất cứ đâu có Internet.

## Mục tiêu và nội dung chính

### Mục tiêu
Mục tiêu của đề tài là xây dựng một hệ thống IoT hoàn chỉnh trên phần cứng thực tế, trong đó ESP32 vừa đóng vai trò là bộ điều khiển trung tâm tại chỗ, vừa là một thiết bị kết nối mạng linh hoạt. Hệ thống đáp ứng ba mục tiêu cốt lõi:
1. **Cấp thức ăn tự động và thủ công:** Đúng thời điểm theo chu kỳ cài đặt, hoặc ngay lập tức khi người dùng yêu cầu.
2. **Giám sát tại khu vực đặt máy:** Phát hiện thú cưng lại gần, theo dõi nhiệt độ và độ ẩm môi trường.
3. **Giám sát & Điều khiển từ xa:** Cho phép chủ nhà tương tác toàn diện thông qua giao thức MQTT và giao diện trực quan Node-RED Dashboard.

---

### Nội dung thực hiện

* **Cấp thức ăn tự động và thủ công:**
  * Thức ăn được dự trữ trong hộp chứa đặt phía trên. Khi có lệnh cho ăn, ESP32 điều khiển động cơ Servo SG90 xoay cơ cấu mở cửa từ 0° lên 90° trong một khoảng thời gian xác định để thức ăn rơi xuống bát, sau đó đóng lại về 0°.
  * Lượng thức ăn mỗi lần được quyết định bởi **thời gian mở cửa** (mặc định 1500 ms), cần hiệu chỉnh thực nghiệm để đạt khẩu phần mong muốn. Thời gian mở có thể thay đổi ngay trên Dashboard.
  * Hỗ trợ ba cách kích hoạt: tự động theo chu kỳ cài đặt (tính bằng phút, bật/tắt được), nhấn nút "Cho ăn ngay" trên Dashboard từ xa, hoặc bấm nút nhấn vật lý trực tiếp trên máy.

* **Phát hiện thú cưng lại gần:**
  * Cảm biến siêu âm HC-SR04 đặt hướng ra khu vực trước máy, đo khoảng cách mỗi 100 ms.
  * Khi có vật thể (thú cưng) tiến vào khoảng cách nhỏ hơn ngưỡng cài đặt (mặc định 30 cm, đổi được trên Dashboard) trong hai lần đo liên tiếp, hệ thống ghi nhận "phát hiện mèo", hiển thị lên LCD và gửi sự kiện lên Dashboard.
  * Dữ liệu giúp chủ nhà biết thú cưng có đến khu vực ăn hay không.

* **Giám sát nhiệt độ và độ ẩm môi trường:**
  * Cảm biến DHT11 đo nhiệt độ và độ ẩm không khí tại vị trí đặt máy, cập nhật mỗi 2 giây.
  * Hiển thị trực tiếp trên LCD, đồng thời hiển thị đồng hồ và biểu đồ lịch sử trên Dashboard, giúp chủ nhà nắm được điều kiện bảo quản thức ăn và môi trường sống của thú cưng.

* **Hiển thị và cảnh báo tại chỗ:**
  * **Màn hình LCD I2C 16x2:** Dòng 1 hiển thị trạng thái (thời gian đếm ngược đến lần cho ăn kế tiếp, `feeding` khi đang cho ăn, `phat hien meo` khi phát hiện thú cưng), dòng 2 hiển thị nhiệt độ và độ ẩm.
  * **Buzzer & LED:** Phát âm thanh và sáng đèn trong suốt thời gian cấp thức ăn.

* **Giao tiếp dữ liệu qua MQTT:**
  * ESP32 kết nối Wi-Fi và giao tiếp với MQTT Broker online theo mô hình Publish/Subscribe.
  * **Publish:** ESP32 gửi trạng thái mỗi giây (trạng thái máy, đếm ngược, khoảng cách, trạng thái phát hiện, nhiệt độ, độ ẩm, số lần đã cho ăn) và các sự kiện cho ăn, phát hiện thú cưng.
  * **Subscribe:** ESP32 đăng ký các topic nhận lệnh từ Dashboard (cho ăn tức thời, thay đổi chu kỳ, thời gian mở cửa, ngưỡng phát hiện, bật/tắt chế độ tự động).
  * Có cơ chế Last Will để Dashboard biết thiết bị đang `online` hay `offline`.
  * Giúp phân tách độc lập giữa thiết bị và giao diện điều khiển, cho phép truy cập từ bất kỳ đâu có kết nối Internet.

* **Xây dựng Dashboard trên Node-RED:**
  * Giao diện thiết kế bằng Node-RED Dashboard, tương thích trên cả máy tính và trình duyệt điện thoại.
  * **Điều khiển:** nút "Cho ăn ngay", công tắc tự động cho ăn, ô nhập chu kỳ (phút), thời gian mở cửa hạt (ms) và ngưỡng phát hiện (cm).
  * **Trạng thái:** trạng thái máy, đếm ngược đến lần cho ăn kế tiếp, cảm biến phát hiện, khoảng cách đo được, tổng số lần, trạng thái thiết bị online/offline.
  * **Lịch sử cho ăn:** số lần hôm nay, lần cho ăn gần nhất, danh sách các lần gần đây (tự động/nút bấm/Dashboard), thời điểm phát hiện thú cưng gần nhất và thông báo bật lên khi phát hiện.
  * **Môi trường:** đồng hồ nhiệt độ, đồng hồ độ ẩm và biểu đồ lịch sử.

* **Môi trường phát triển và phần mềm:**
  * Mã nguồn vi điều khiển ESP32 được lập trình và quản lý trên môi trường **PlatformIO / Arduino**.
  * Quy trình phát triển: Sử dụng nền tảng mô phỏng **Wokwi** để kiểm tra logic trước khi lắp ráp phần cứng, sau đó nạp code thực tế để thử nghiệm mạch vật lý.

---

### Luồng vận hành hệ thống

1. **Khởi tạo:** Cấp nguồn cho thiết bị, ESP32 khởi động, kết nối Wi-Fi và thiết lập liên lạc với MQTT Broker. Máy vẫn hoạt động cục bộ (nút bấm, hẹn giờ) nếu mất mạng.
2. **Giám sát liên tục:** ESP32 đo khoảng cách bằng HC-SR04, đọc nhiệt độ - độ ẩm từ DHT11 và kiểm tra trạng thái nút nhấn.
3. **Cập nhật dữ liệu:** Dữ liệu được hiển thị trên màn hình LCD tại chỗ, đồng thời Publish lên MQTT Broker để cập nhật theo thời gian thực trên Node-RED Dashboard.
4. **Xử lý lệnh cho ăn:** Khi hết chu kỳ tự động, hoặc nhận tín hiệu từ nút bấm vật lý hoặc lệnh trên Dashboard, ESP32 bật Buzzer và LED, hiển thị `feeding` trên LCD, điều khiển Servo SG90 mở cửa xả trong thời gian cấu hình rồi đóng lại.
5. **Ghi nhận & Báo cáo:** Hoàn tất chu trình cho ăn, ESP32 tăng bộ đếm, gửi sự kiện cho ăn (nguồn kích hoạt, thời gian mở, số lần) lên MQTT để Dashboard cập nhật lịch sử. Khi phát hiện thú cưng lại gần, ESP32 gửi sự kiện để Dashboard hiện thông báo.

### Hướng phát triển
* Bổ sung Loadcell 1kg kết hợp module HX711 để cân khối lượng thức ăn trong bát, định lượng chính xác theo gram và ngăn đổ thêm khi bát còn đầy.
* Dùng cảm biến siêu âm đặt ở nắp hộp để đo mức thức ăn dự trữ và cảnh báo khi sắp cạn.
* Thêm cảm biến chuyển động PIR để phân biệt vật nóng đang chuyển động (thú cưng) với đồ vật.
* Gửi thông báo qua ứng dụng nhắn tin (ví dụ Telegram) khi cạn thức ăn hoặc cảm biến báo bất thường.

## Sơ đồ khối

<img width="1679" height="817" alt="image" src="https://github.com/user-attachments/assets/dc0584f6-2eee-4c23-b49a-4f5d4ceff9f5" />

## Sơ đồ mạch

Sơ đồ nguyên lý được vẽ bằng KiCad, chia thành 5 khối chức năng.

**Khối nguồn:** pin sạc 18650 qua đầu nối 2 chân, công tắc nguồn SPDT, rồi mạch giảm áp Buck 5V 3A tạo ra đường +5V cấp cho ESP32 (chân VIN), servo, LCD và HC-SR04. Các GND nối chung.

<img width="562" height="274" alt="image" src="https://github.com/user-attachments/assets/ebc78e0e-b40d-4b7d-9229-59d7c6d6646e" />
<img width="703" height="432" alt="image" src="https://github.com/user-attachments/assets/935aca29-5a2b-4377-bdca-8230eb63fc2f" />
<img width="788" height="435" alt="image" src="https://github.com/user-attachments/assets/d4015c42-814a-4470-9eb3-4bc4965c16b8" />
<img width="537" height="543" alt="image" src="https://github.com/user-attachments/assets/bb660481-d684-4fde-8ce1-4c8e6d21ac07" />
<img width="478" height="416" alt="image" src="https://github.com/user-attachments/assets/0727068e-79cb-46c4-8f81-88491315b7df" />






### Bảng đấu nối chân ESP32

| Linh kiện | Chân linh kiện | Chân ESP32 / Nguồn | Ghi chú |
| :--- | :--- | :--- | :--- |
| Mạch Buck 5V 3A | OUT+ / OUT- | +5V (chân VIN) / GND | Nguồn chung cho toàn mạch |
| Servo SG90 | SIG | GPIO18 | VCC 5V, GND chung |
| LCD 1602 I2C | SDA / SCL | GPIO21 / GPIO22 | VCC 5V, địa chỉ I2C `0x27` |
| HC-SR04 | TRIG | GPIO5 | VCC 5V |
| HC-SR04 | ECHO | GPIO19 | Qua cầu phân áp: điện trở 1kΩ nối tiếp, 2kΩ xuống GND (ECHO ra 5V, ESP32 chỉ chịu 3,3V) |
| DHT11 | DATA | GPIO27 | VCC 3V3, GND chung |
| Buzzer 5V | + | GPIO26 | Chân còn lại nối GND |
| LED + điện trở 220Ω | Anode / Cathode | GPIO25 / GND | Điện trở nối tiếp với LED |
| Nút nhấn | 1 chân | GPIO14 | Chân còn lại nối GND, dùng điện trở kéo lên nội bộ |
| Tụ 470µF | + / - | +5V / GND | Đặt gần servo, giảm sụt áp khi servo khởi động |

## Danh mục linh kiện phần cứng

| STT | Tên linh kiện | Hình ảnh thực tế |
| :---: | :--- | :---: |
| **1** | **ESP32 DevKit** | <img width="120" alt="image" src="https://github.com/user-attachments/assets/3d41a465-229d-4b1f-a2c9-38631093aaf4" /> |
| **2** | **Pin sạc 18650 và đầu nối 2 chân** | *(thêm ảnh thực tế)* |
| **3** | **Công tắc nguồn SPDT** | *(thêm ảnh thực tế)* |
| **4** | **Mạch giảm áp Buck 5V 3A** | <img width="100" alt="image" src="https://github.com/user-attachments/assets/47093302-760d-4f8f-bac1-15169fb40562" /> |
| **5** | **Cảm biến siêu âm HC-SR04** | <img width="100" alt="image" src="https://github.com/user-attachments/assets/6d18c600-7f42-4e59-bc5b-86571dca4631" /> |
| **6** | **Cảm biến nhiệt độ - độ ẩm DHT11** | <img width="100" alt="DHT11" src="images/dht11.png" /> |
| **7** | **Động cơ Servo SG90** | <img width="100" alt="image" src="https://github.com/user-attachments/assets/6586d334-b5c8-4d44-88bf-217b7b600114" /> |
| **8** | **Màn hình LCD 1602 (I2C)** | <img width="100" alt="image" src="https://github.com/user-attachments/assets/74a7357c-eced-4e86-b988-736844887be6" /> |
| **9** | **Còi Buzzer 5V** | <img width="80" alt="image" src="https://github.com/user-attachments/assets/3f54940f-8488-45d7-af0d-4d472233ed49" /> |
| **10** | **Đèn LED báo hiệu** | <img width="60" alt="image" src="https://github.com/user-attachments/assets/6519795e-31e8-44f3-b68e-14f9674c8e08" /> |
| **11** | **Nút nhấn (Push Button)** | <img width="80" alt="image" src="https://github.com/user-attachments/assets/ce5f977e-5aac-4d4a-852a-8e6d98bb66f1" /> |
| **12** | **Tụ hóa 470µF và điện trở (220Ω, 1kΩ, 2kΩ)** | <img width="62" height="67" alt="image" src="https://github.com/user-attachments/assets/c7965536-db02-4a79-b98a-dba4293ef76d" />
 |

## Chức năng chi tiết từng linh kiện phần cứng

Trong hệ thống máy cho ăn thông minh, mỗi linh kiện đảm nhận một nhiệm vụ chuyên biệt, phối hợp nhịp nhàng với nhau để tạo thành một chu trình khép kín từ đo lường, xử lý đến chấp hành và giám sát:

* **1. ESP32 DevKit (Vi điều khiển trung tâm)**
  * **Chức năng:** Là "bộ não" của toàn bộ hệ thống. ESP32 thu thập dữ liệu từ các cảm biến (siêu âm, DHT11) và nút nhấn, xử lý logic điều khiển các ngoại vi (Servo, LCD, Buzzer, LED) và duy trì kết nối Wi-Fi để truyền/nhận dữ liệu thời gian thực với MQTT Broker và Node-RED Dashboard.

* **2. Pin sạc 18650 và đầu nối**
  * **Chức năng:** Là nguồn điện di động của hệ thống, cho phép máy hoạt động độc lập không cần cắm điện lưới. Pin được nối vào mạch qua đầu nối 2 chân.

* **3. Công tắc nguồn SPDT**
  * **Chức năng:** Đóng/ngắt nguồn điện từ pin tới mạch giảm áp, giúp bật tắt toàn bộ thiết bị bằng tay.

* **4. Mạch giảm áp Buck 5V 3A (DC-DC)**
  * **Chức năng:** Chuyển đổi và ổn định điện áp từ pin sạc xuống mức chuẩn 5V (tối đa 3A), cấp nguồn an toàn, ổn định cho ESP32, động cơ Servo, cảm biến siêu âm và màn hình LCD hoạt động mà không bị sụt áp.

* **5. Cảm biến siêu âm HC-SR04**
  * **Chức năng:** Đo khoảng cách từ cảm biến tới vật phía trước bằng sóng siêu âm. Khi có thú cưng tiến lại gần hơn ngưỡng cài đặt (mặc định 30 cm), hệ thống ghi nhận sự hiện diện, hiển thị `phat hien meo` trên LCD và gửi sự kiện lên Dashboard. Khác với cảm biến chuyển động PIR, siêu âm phát hiện được mọi vật thể trong vùng đo, kể cả khi vật đứng yên.

* **6. Cảm biến nhiệt độ - độ ẩm DHT11**
  * **Chức năng:** Đo nhiệt độ và độ ẩm không khí tại vị trí đặt máy. Dữ liệu được hiển thị trên LCD và gửi lên Dashboard dưới dạng đồng hồ và biểu đồ lịch sử, giúp chủ nhà theo dõi điều kiện bảo quản thức ăn và môi trường của thú cưng.

* **7. Động cơ Servo SG90**
  * **Chức năng:** Đóng vai trò là cơ cấu chấp hành chính. Nhận tín hiệu xung PWM từ ESP32 để xoay trục từ 0° lên 90°, mở cửa xả thức ăn từ thùng chứa xuống bát trong khoảng thời gian xác định, sau đó đóng lại.

* **8. Màn hình LCD 1602 (giao tiếp I2C)**
  * **Chức năng:** Hiển thị trực quan các thông tin vận hành tại chỗ: thời gian đếm ngược đến lần cho ăn kế tiếp, trạng thái `feeding` hoặc `phat hien meo`, nhiệt độ và độ ẩm, tình trạng kết nối MQTT. Giúp người dùng theo dõi trực tiếp khi đứng cạnh thiết bị.

* **9. Còi Buzzer 5V**
  * **Chức năng:** Phát ra tín hiệu âm thanh tại chỗ trong suốt thời gian cấp thức ăn, báo hiệu cho người dùng và thú cưng biết đang đến bữa ăn.

* **10. Đèn LED báo hiệu**
  * **Chức năng:** Cung cấp tín hiệu trực quan bằng ánh sáng, sáng lên trong suốt thời gian máy thực hiện cấp thức ăn.

* **11. Nút nhấn (Push Button)**
  * **Chức năng:** Cho phép người dùng chủ động thao tác thủ công ngay trên thiết bị (bấm để kích hoạt nhanh lệnh cho ăn ngay lập tức) mà không cần phụ thuộc vào điện thoại hay giao diện máy tính.

* **12. Tụ hóa 470µF và các điện trở**
  * **Tụ 470µF:** đặt song song nguồn 5V của servo, hấp thụ xung dòng khi servo khởi động để tránh sụt áp làm ESP32 khởi động lại.
  * **Điện trở 1kΩ + 2kΩ:** cầu phân áp cho chân ECHO của HC-SR04, hạ mức 5V xuống khoảng 3,3V để bảo vệ chân GPIO của ESP32.
  * **Điện trở 220Ω:** hạn dòng cho đèn LED.

## Thiết kế giao tiếp MQTT

Broker công cộng `broker.hivemq.com`, cổng 1883. Mọi topic nằm dưới tiền tố `petfeeder/<DEVICE_ID>/` (mặc định `DEVICE_ID = tam01`) để không trùng với người dùng khác.

| Topic | Hướng | Nội dung (ví dụ) |
| :--- | :---: | :--- |
| `.../cmd/feed` | Dashboard → ESP32 | `{"source":"dashboard"}` |
| `.../cmd/config` | Dashboard → ESP32 | `{"interval_min":60,"open_ms":1500,"auto":true,"detect_cm":30}` (khóa nào cũng tùy chọn) |
| `.../status` | ESP32 → Dashboard | `{"state":"idle","auto":true,"next_feed_s":42,"cat":false,"dist_cm":57,"temp":29,"hum":70,"count":3}` (mỗi 1 giây) |
| `.../event/feed` | ESP32 → Dashboard | `{"source":"auto","duration_ms":1500,"count":3}` |
| `.../event/cat` | ESP32 → Dashboard | `{"detected":true}` |
| `.../online` | ESP32 → Dashboard | `online` / `offline` (retained, Last Will) |

`source` có thể là `auto`, `button` hoặc `dashboard`.

## Hướng dẫn cài đặt

1. Cài **PlatformIO** (VS Code). Tạo project ESP32 DevKit, đặt `platformio.ini` ở thư mục gốc và `main.cpp` vào thư mục `src/`. Thư viện được tải tự động: `LiquidCrystal_I2C`, `ESP32Servo`, `PubSubClient`, `ArduinoJson`, `DHT sensor library`, `Adafruit Unified Sensor`.
2. Sửa `WIFI_SSID`, `WIFI_PASS` (và `DEVICE_ID` nếu cần) ở đầu `main.cpp`, rồi nạp code. Mạng Wi-Fi 2.4GHz và có Internet.
3. Trong Node-RED, cài `node-red-dashboard`, vào menu `Import`, chọn file flow trong thư mục `node-red/`, bấm `Deploy`.
4. Mở Dashboard tại `http://<địa chỉ máy chạy Node-RED>:1880/ui`.

## Cấu trúc repo

```
pet-feeder/
├── README.md
├── platformio.ini
├── src/
│   └── main.cpp
├── node-red/        # flow xuất ra dạng JSON
├── hardware/        # file KiCad, sơ đồ nguyên lý
└── images/
```


## Tài liệu tham khảo

### Datasheet linh kiện
1. Espressif Systems, *ESP32 Series Datasheet*. [https://www.espressif.com/documentation/esp32_datasheet_en.pdf](https://www.espressif.com/documentation/esp32_datasheet_en.pdf)
2. Datasheet cảm biến siêu âm HC-SR04.
3. Aosong, Datasheet cảm biến nhiệt độ - độ ẩm DHT11.
4. Datasheet động cơ Servo SG90.
5. Datasheet module LCD 1602 và mạch giao tiếp I2C (PCF8574).

### Phần mềm và thư viện
1. PlatformIO Docs: [https://docs.platformio.org/](https://docs.platformio.org/)
2. PubSubClient (MQTT cho Arduino): [https://github.com/knolleary/pubsubclient](https://github.com/knolleary/pubsubclient)
3. ESP32Servo: [https://github.com/madhephaestus/ESP32Servo](https://github.com/madhephaestus/ESP32Servo)
4. Adafruit DHT sensor library: [https://github.com/adafruit/DHT-sensor-library](https://github.com/adafruit/DHT-sensor-library)
5. ArduinoJson: [https://arduinojson.org/](https://arduinojson.org/)
6. Node-RED: [https://nodered.org/](https://nodered.org/)
7. node-red-dashboard: [https://flows.nodered.org/node/node-red-dashboard](https://flows.nodered.org/node/node-red-dashboard)
8. HiveMQ Public MQTT Broker: [https://www.hivemq.com/mqtt/public-mqtt-broker/](https://www.hivemq.com/mqtt/public-mqtt-broker/)
9. Hackaday, nguồn tham khảo ý tưởng dự án: [https://hackaday.com/](https://hackaday.com/)
