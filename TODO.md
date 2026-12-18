# 待办

## Console 的 TTY 管理

- [ ] 为每个 Console 维护已绑定的 TTY 集合。
- [ ] 增加绑定、解绑接口，并校验 TTY 所属的 Console。
- [ ] 完善焦点切换，解绑焦点 TTY 时清除或转移焦点。
- [ ] 验证切换 Console 和 TTY 后的键盘分发与后台输出。

TTY 集合可使用数组或链表，焦点通过单独的指针记录。当前 Console 仅保存焦点 TTY 指针，尚未维护完整集合。
