# Ocean Survival — Beyond the Horizon

**v1.5.0 · Unreal Engine 5.9 · C++20 · chơi đơn · góc nhìn thứ nhất và thứ ba**

**Cảnh quan quần đảo** · [Chơi thử](ChoiThu.bat) · [Kéo để so sánh hình ảnh](Docs/Preview/QuanDao/SoSanh.html) · [Danh mục Fab](Docs/ThuVienFab.md)

Game dùng nội dung từ 28 gói Fab cho rừng, vách núi, thác nước và bờ biển. Mặc định là mức Điện ảnh. Nhấn **F7** để chuyển mức đồ họa và **F3** để xem hiệu năng. Xem [khu vực nên ghé và kết quả kiểm tra](Docs/CanhQuanFab.md).

![Thác Mây trên Đảo Bình Minh](Docs/Preview/QuanDao/BoSuoi.png)

Bạn tỉnh lại trên bãi cát ở Đảo Bình Minh. Hãy tìm nước, chế tạo đồ, kiếm thức ăn, dựng nhà và đóng bè sang Đảo San Hô hoặc Đảo Mỏm Đá. Sau khi cập bờ, bạn có thể tiếp tục sinh tồn tự do.

**Mới trong v1.5** — Đảo Bình Minh có thêm bán đảo phía nam và 180 điểm tài nguyên. Đi về phía nam qua rừng tre và sống núi để tìm đèo. Rừng quế trên sườn khô chuyển dần sang sung và dương xỉ ở sườn ẩm. Nhấn **M** để xem hình dáng đảo mới.

Bản v1.5 đọc được ô lưu v1.4. **Nếu định quay lại v1.4, hãy giữ bản sao ô lưu cũ trước khi ghi trong v1.5.** Định dạng sau khi ghi là OSV2. Bè mắc trên phần đất mới được chuyển ra vùng nước gần đó.

## Giao diện sinh tồn

[Tổng quan](Docs/Preview/Hub/Overview.png) · [Túi đồ](Docs/Preview/Hub/Backpack.png) · [Xây dựng](Docs/Preview/Hub/Build.png) · [Hải đồ](Docs/Preview/Hub/Chart.png) · [Sổ tay](Docs/Preview/Hub/Guide.png)

Nhấn **I** để mở **Tổng quan**. Bên trái là mục tiêu, thể trạng và hành trang. Bên phải là bản đồ và danh sách điểm đến. Chọn bằng chuột, con lăn, **W/S** hoặc phím **1–6**. Trại và bè xuất hiện trong danh sách sau khi xây. Nhấn **M** để xem điểm đang chọn trên hải đồ lớn, **E** để ghim lên la bàn và **R** để bỏ ghim. Ghim chỉ dùng trong phiên hiện tại.

Nhấp vào hàng hành trang hoặc nhấn **Tab** để mở túi đồ và chế tạo. Nhấn **B** để chọn công trình bằng **A/D**, **H** để xem sổ tay và cài đặt, **Q** để trở lại trò chơi.

## Mở game và chỉnh tay trong UE5

Mở `OceanSurvival.uproject` bằng Unreal Editor 5.9. Bấm **Play** để tạo cảnh trên bản đồ Entry, sau đó nhấn **Enter**. Bản đồ trống khi dừng là bình thường.

Trong **Tools → Ocean Survival**, chọn **Tay phải · Rìu đá** hoặc **Tay trái · Giáo**. Bạn cũng có thể mở `CR_Riu_Phai` hoặc `CR_Giao_Trai` trong `Content/OceanRigs`. Mỗi ngón có ba khớp từ 01 ở gốc đến 03 gần đầu ngón. Thumb là ngón cái, Index là ngón trỏ, Middle là ngón giữa, Ring là ngón áp út và Pinky là ngón út.

Chọn một điểm màu hoặc tên kết thúc bằng `_CTRL` trong Rig Hierarchy. Nhấn **E** để thử xoay. Chỉnh **Details → Value → Initial → Rotator** để đặt góc mặc định, sau đó **Compile → Save** và chạy lại **Play**. Các khớp con đi theo khớp cha. Cán dụng cụ cố định. Khi xoay nhiều, kiểm tra ngón tay từ hai phía để tránh xuyên cán.

Mở **Tools → Ocean Survival → Đồ họa và tư thế cầm** để đổi tay cầm rìu, hiện thêm tay sau khi cầm giáo và chỉnh ánh sáng, cây hoặc nước. Khi đang ở màn hình chính trong Play, dùng mục **Cảnh trong Play** để xem thử từng tư thế.

Xem [ảnh chụp trong UE5](Docs/Preview/v15) và [kết quả đo hiệu năng](Docs/HieuNang15.md). 22 ảnh đầu cùng góc máy với [v1.4](Docs/Preview/v14). Các ảnh tiếp theo chụp bán đảo phía nam và hải đồ. Ảnh v1.5 được chụp trực tiếp từ UE5 trên macOS. Các cảnh có giao diện dùng túi đồ mẫu. Đợt cập nhật Fab được kiểm tra trong chế độ game trên Windows.

## Chạy thử trên Windows

1. Giải nén toàn bộ dự án vào một thư mục có quyền ghi, chẳng hạn `D:\Games\OceanSurvival`.
2. Chuẩn bị Unreal Engine **5.9** và công cụ biên dịch C++ cho Windows tương thích với bản UE đã cài.
3. Nhấp đúp **ChoiThu.bat**. Tệp này biên dịch mã C++, tạo các vật liệu và texture cần thiết rồi mở chế độ chơi trong cửa sổ. Lần đầu có thể cần chờ Unreal biên dịch shader.
4. Nhấn **Enter** để bắt đầu, **C** để tiếp tục nếu đã lưu, hoặc **Q** để thoát ở màn hình chính.

Nếu cài Unreal ở ổ khác, mở Command Prompt tại thư mục dự án và đặt đường dẫn trước khi chạy.

```bat
set "UE_ROOT=D:\Epic Games\UE_5.9"
ChoiThu.bat
```

Để mở trình biên tập, chạy `Scripts\UE5.bat editor`. Màn chơi được tạo khi nhấn **Play**. Khi dừng, bản đồ Entry trống là bình thường. Dùng **P** để tạm dừng vì Unreal Editor có thể bắt phím Esc.

## Khám phá rừng núi

Trò chơi mở ở **góc nhìn thứ nhất**. Nhịp tay đi theo bước chân, giảm khi đứng lại và thay đổi khi lội nước. Hướng nhìn đi theo chuột. Dùng **V** để xem toàn thân, giữ **Alt trái** và rê chuột để xoay quanh người, lăn chuột để chỉnh khoảng cách. Nhấn **J** để tháo hoặc đội nón.

Để đến **Thác Mây**, từ chỗ xuất phát trên đảo Bình Minh, quay la bàn về **140°**, đi khoảng **25 m** tới suối. Rẽ theo dòng nước về phía núi, đi ngược dòng qua ba ghềnh cho tới hồ dưới chân thác. Dùng **M** để xem điểm màu xanh viền trắng cùng khoảng cách và hướng. Lội giữa dòng sẽ chậm hơn đi trên bờ. Tránh các khối đá lớn, chọn chỗ khô để dựng trại. Chưa có cơ chế lấy nước suối để uống.

Từ bãi xuất phát ở Bình Minh, quay về **nam (180°)** trên la bàn, đi khoảng 23 m, tránh các thân dừa trên đường. Cụm tre đầu tiên mọc ở chân dốc. Đi tiếp theo hướng nam lên khoảng 45 m tính từ bãi xuất phát để gặp rừng quế. Khi đến sát và hướng vào cây, tên loài sẽ hiện nếu đang rảnh tay và không có vật dụng khác cần tương tác. Tre và quế có va chạm, hiện dùng để nhận diện cảnh quan. Cây dừa vẫn là nguồn gỗ có thể chặt.

## Chuyến đi đầu tiên

1. Nhìn xuống quả dừa ngay trước mặt. Nhấn **E**, chọn **5** rồi bấm chuột trái để ăn và uống nước dừa. Nhặt thêm gỗ, đá và lá cọ quanh đó.
2. Nhấn **Tab**, chọn rìu bằng **W/S**, nhấn **Enter**. Đến gần cây dừa và chặt ba nhát bằng chuột trái. Mỗi cây cho 6 gỗ, 3 lá và 2 quả dừa.
3. Gom 3 gỗ và 3 đá. Nhấn **B**, chọn **Lửa trại**, nhấn **Enter** rồi bấm chuột trái trên nền đất khô để đặt. Làm giáo, lại gần cá ngoài bãi cạn hoặc cua trên cát, nhấn **2** rồi chuột trái. Trở về lửa, nhấn **E** để nướng và **6** rồi chuột trái để ăn.
4. Làm búa, nhấn **B** và chọn nhà gỗ. Chọn chỗ bằng phẳng, nhấn **R** để xoay. Hình xanh cho phép đặt, hình đỏ báo vị trí không hợp lệ. Đứng gần nhà và nhấn **E** để nghỉ đến bình minh nếu còn đủ thức ăn và nước.
5. Nhấn **F5** để lưu. Lội ra mép biển, chọn bè trong **B**, hướng mũi bè ra biển rồi đặt. Dùng **E** lên bè, **M** xem hải đồ, **W/S** tiến lùi, **A/D** đổi hướng. Khi chạm bãi cạn, nhấn **E** và đi bộ lên bờ để ghi nhận hành trình.

| Công thức | Gỗ | Đá | Lá cọ | Điều kiện |
|---|---:|---:|---:|---|
| Rìu đá | 2 | 2 | 1 | |
| Giáo | 2 | 1 | 1 | |
| Búa đá | 2 | 2 | 1 | |
| Lửa trại | 3 | 3 | 0 | Nền khô |
| Nhà gỗ | 9 | 0 | 5 | Có búa, nền phẳng |
| Bè gỗ | 10 | 0 | 4 | Có búa, đủ độ sâu |

## Điều khiển

| Phím | Hành động |
|---|---|
| V, J | Đổi góc nhìn, đội hoặc cất nón lá |
| Giữ Alt trái và rê chuột | Xoay máy quanh người khi ở ngôi thứ ba. Thả Alt để tiếp tục tương tác |
| Con lăn khi ở ngôi thứ ba | Đưa máy quay lại gần hoặc ra xa |
| WASD, chuột | Di chuyển, nhìn quanh |
| Shift, Space | Chạy hoặc bơi nhanh, nhảy trên cạn |
| Giữ Ctrl rồi thả | Lặn rồi tự nổi lên |
| E | Nhặt, dùng công cụ đúng mục tiêu, nướng, nghỉ, lên hoặc xuống bè |
| 1, 2, 3, 4, 5, 6 | Rìu, giáo, búa, dao phay, dừa, đồ nướng |
| Giữ F | Quan sát vật đang cầm ở góc thứ nhất |
| Chuột trái | Sử dụng hoặc xác nhận vị trí xây |
| I | Xem chỉ số sinh tồn, nhiệm vụ, vị trí và các đảo đã đến |
| Tab, B | Mở túi đồ hoặc vòng chọn công trình |
| W/S, con lăn, Enter | Chọn và xác nhận công thức |
| R, Q hoặc chuột phải | Xoay 30°, hủy xây hoặc cất đồ |
| H, M, P | Hướng dẫn, hải đồ, tạm dừng |
| F6 | Chuyển giữa hiện đủ, ẩn giao diện và ẩn nhân vật, vật cầm tay và giao diện |
| F3 | Hiện số khung hình mỗi giây |
| F5, F9 | Ghi và tải một ô lưu cục bộ |
| P rồi Q | Lưu và thoát |
| Enter sau khi gục ngã | Hồi sinh ở nhà hoặc trên bãi biển, giữ đồ |

**Lưu ý về bản lưu** — Trò chơi có một ô lưu thủ công. F5 hoặc lưu khi thoát sẽ thay thế lần lưu trước. F9 bỏ tiến trình từ sau lần lưu gần nhất. Bắt đầu hành trình mới chỉ thay thế bản lưu khi bạn ghi lại. Cửa sổ xem trước công trình không tiêu vật liệu và không được lưu.

## Đóng gói

Đóng Unreal Editor trước khi biên dịch lại. Nhấp đúp **DongGoi.bat** để tạo bản **Development** cho Windows 64-bit. Nếu thành công, mở `Builds\Windows\OceanSurvival.exe`. Giữ nguyên cả thư mục `Windows` khi chuyển máy. Tệp thực thi cần dữ liệu đã đóng gói đi kèm.

Xem [kiến trúc và cách thay đổi game](Docs/KienTruc.md) và [hướng dẫn kiểm thử](Docs/KiemThu.md).
