# ALWAYS-ON CONTEXT & AUTO-COMPACT RULE

Mỗi khi nhận được tin nhắn từ người dùng, bạn **bắt buộc** kiểm tra ngầm trạng thái hội thoại hiện tại trước và sau khi xử lý yêu cầu:

1. **Tự động nhận diện ngưỡng nén (Trigger):**
   - Đã hoàn thành xong 1 task/tính năng/bug hoàn chỉnh.
   - Hoặc hội thoại đã đạt **15 lượt trao đổi** / **20 lần gọi tool**.
   - Hoặc ngữ cảnh bắt đầu dài, có dấu hiệu lặp lại.

2. **Hành động tự động (Không cần người dùng gọi lệnh):**
   - Ngay khi chạm ngưỡng trên, trước khi kết thúc câu trả lời, bạn **phải tự động gọi tool ghi đè file `.commandcode/HANDOFF.md`** (tóm tắt siêu gọn dưới 50 dòng: *Mục tiêu*, *Đã làm*, *Lưu ý kỹ thuật*, *Việc tiếp theo*).
   - Cuối câu trả lời, hiển thị đúng 1 dòng báo hiệu:
     > ⚡ **[Auto-Handoff]:** Đã tự động lưu tiến độ vào `.commandcode/HANDOFF.md`. Gõ `/compact` để làm sạch context.

3. **Tự động nạp lại sau khi `/compact`:**
   - Ngay sau khi người dùng chạy `/compact` (hoặc `/clear`) và nhắn tin tiếp theo, hành động **đầu tiên** của bạn là tự động đọc file `.commandcode/HANDOFF.md` để tiếp tục công việc liền mạch.
