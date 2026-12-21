># M2-Planet
>The PLAtform NEutral Transpiler, when combined with mescc-tools;
>allows one to compile a subset of the C language into working binaries
>with introspective steps inbetween.
>
>A lovely set of examples of M2-Planet programs are in tests but the most
>surprising part of all M2-Planet can self-host M2-Planet.
>
>Further more M2-Planet is cross-platform and self-hosting across platforms
>with fully deterministic builds enabling perfect reproducibility.

这里是 M2-Planet 的一个 Fork

本仓库的目的是为了 [RISC-Wind](https://github.com/starwindv/risc-wind)(简称"Wind") 提供一个简单的 C 编译器,

我们使用 Windows 上的 M2 以"Wind"作为后端编译 M2, 得到 WindAssembly (记为 a1), 之后用 windasm 编译到 wind 的机器码(记为 b1)

在 Wind 上运行 b1 来编译 M2 自身, 得到新的 WindAssembly (记为 a2), 我们经过哈希发现 a2 与 a1 完全相等, 算是变相验证了 Wind 自身逻辑基本合理

---

本项目在保留许可证(gpl-3)的情况下移除了对其它后端的支持, 使其特化为 RISC-Wind 上的精简版本

本项目遵循 GPL-3, 并在遵守[原仓库](https://github.com/oriansj/M2-Planet)要求下, 授权 M2libc/wind 下的代码 Runtime Library Exception
