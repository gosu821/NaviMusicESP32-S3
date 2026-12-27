@RULES.md

# Phần riêng cho Claude Code: quy trình subagent

Dùng khi làm tính năng mới, refactor, sửa lỗi phức tạp, hoặc khi người dùng gọi `/pipeline`. Việc nhỏ (hỏi đáp, sửa vài dòng) làm trực tiếp.

| Bước | Subagent | Model | Việc | Xong khi |
| :-- | :-- | :-- | :-- | :-- |
| 1 | `planner` | opus | Lập kế hoạch, chỉ đọc | Kế hoạch nêu rõ file cần sửa và cách kiểm tra |
| 2 | `searcher` | haiku | Tìm file, hàm, biến | Mỗi mục trong kế hoạch có file và dòng |
| 3 | `editor` | sonnet | Sửa code | Mọi bước trong kế hoạch đã sửa |
| 4 | `tester` | haiku | Build, test | Build qua; lỗi thì trả log cho `editor` rồi chạy lại |
| 5 | `reviewer` | opus | Rà `git diff`, lỗi biên, bảo mật | Không còn lỗi phải sửa |

Chạy tuần tự. Agent chính giữ việc commit, push, HANDOFF và báo cáo. Cùng một lỗi build sửa 3 lần không qua thì dừng và hỏi người dùng.

Định nghĩa từng subagent: `.claude/agents/`. Nếu môi trường không nạp được chúng, dùng subagent chung với đúng model trong bảng và nội dung file tương ứng.
