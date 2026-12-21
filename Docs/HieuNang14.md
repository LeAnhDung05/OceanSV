# Hiệu năng cảnh đảo v1.4

UE 5.9 chạy trên Mac M1 Pro 16 GB với Metal SM5. Bảng ghi thời gian khung hình do UE báo, tính bằng ms. Số nhỏ hơn cho thấy cảnh chạy nhanh hơn. Mỗi cảnh có hai lượt, mỗi lượt lấy 40 khung sau 12 khung làm nóng. Mỗi phiên đo có tổng cộng 480 khung. Cột A và B là hai phiên độc lập cùng bản v1.4.

| Cảnh | Trung vị v1.3.1 | Trung vị A | Trung vị B | P95 v1.3.1 | P95 A | P95 B |
|---|---:|---:|---:|---:|---:|---:|
| Rừng tre | 29,39 | 24,84 | 22,38 | 400,00 | 34,45 | 24,59 |
| Ven suối | 32,27 | 24,56 | 23,23 | 35,90 | 32,37 | 24,14 |
| Mép sóng | 16,59 | 17,07 | 15,71 | 17,50 | 29,81 | 16,52 |
| Qua ranh giới ô rừng | 29,63 | 22,45 | 21,98 | 32,06 | 25,09 | 22,96 |
| Qua ranh giới ô ven suối | 31,92 | 23,45 | 23,28 | 33,49 | 24,91 | 23,81 |
| Qua ranh giới ô bãi cát | 16,73 | 15,86 | 15,73 | 17,73 | 16,58 | 16,60 |

95% số khung có thời gian không vượt quá P95. Bản cũ có 14 khung trên 50 ms, phần lớn lúc mới vào rừng. Hai phiên v1.4 có lần lượt 6 và 0 khung trên 50 ms. UE giới hạn số ghi ở 400 ms nên độ trễ thực tế của các khung chậm nhất có thể lớn hơn. Thời gian khung ở bờ biển còn dao động, nhất là trong lượt đầu. Chưa đo khi chơi dài hoặc trên Windows.

Dung lượng bộ nhớ thường trú cực đại của tiến trình đo bằng `/usr/bin/time -l` là 2,87 GB ở v1.3.1 và 1,58–1,77 GB ở v1.4. Chi phí CPU trung vị cho riêng lưới biển ở rừng tre giảm từ 3,42 xuống 0,91–1,18 ms. Ở bờ biển, chi phí này từ 3,17 xuống 2,09 ms trong phiên B, nhưng lên 3,60 ms trong phiên A.

## Cách kiểm tra

Tuyến [PerfViews14.txt](../Tests/PerfViews14.txt) được nạp qua `Saved/IslandStills/views.txt` khi chạy UnrealEditor-Cmd ở chế độ `-game -OceanStills -RenderOffscreen -NoTextureStreaming -ForceRes -ResX=1280 -ResY=720` trên bản đồ Entry. Tỷ lệ kết xuất 100%, Sharpen 0,42, SSR 3 và VolumetricFog.GridPixelSize 8. Các ảnh minh họa chụp riêng ở 1920 × 1080, dùng [16 góc đối chiếu](../Tests/ReviewViews.txt) và [6 góc bổ sung](../Tests/ScenicViews14.txt). Ảnh có giao diện dùng túi đồ mẫu trong chế độ kiểm tra.

Dữ liệu trích từ nhật ký gồm tên cảnh, khung, chi phí CPU của Present, phần CPU của biển và khoảng thời gian khung. Lệnh sau kiểm tra thứ tự, số mẫu và in lại số liệu từ thư mục dự án.

```sh
python3 Tests/report-performance.py Docs/Perf14/v131.txt Docs/Perf14/v14-a.txt Docs/Perf14/v14-b.txt
```

Bản Mac đã qua 33 kiểm tra mô phỏng và ba bài tự động trong UE5. Kiểm tra hình học đối chiếu đường biên các mảnh địa hình, số tam giác, độ chính xác tọa độ nước và việc chuyển giữa đất, bờ và biển. Kiểm tra tài nguyên nạp từng lưới trong OceanGrove, các mức chi tiết, kênh UV và vật liệu. Các Control Rig gốc được giữ nguyên.
