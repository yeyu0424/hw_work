# ArkTS 合作项目落地

## 01 使用流程 · 生命周期提取

1. **环境配置**：进入 `include/taint_analyzer/rules/arkUI` 目录，激活 Python 环境并完成 `.env` 配置
   - // 环境准备及依赖下载
2. **文档获取**：执行 `python main.py index`，获取并锁定官方发布文档
   - // 文档来源：github.com/openharmony/docs（指定版本）
3. **规则生成**：执行 `python main.py analysis --resume`，生成四类规则及独立报告
   - // 借助大模型提取生命周期函数及 source、sink 等 JSON 文件
4. **规则校验**：执行 `python main.py validate --rules data/outputs/api20/rules` 校验规则包，并结合 `evidence.json` 与 `review.json` 进行人工核验
   - // 验证规则文件格式正确性

**注意事项**

1. ArkTS 官方文档规模较大（约 1.7K+ 个文件），生命周期提取阶段需耗时数十小时、调用大模型约 37K+ 次、消耗约 1 亿 token，运行期间请确保环境稳定并关注模型资源配额。
2. ArkTS 文档大版本约一年发布一次；小版本变更可直接手动修改 JSON 规则文件，无需重新执行大模型全量提取。
3. 提取质量取决于模型能力：模型推理能力越强，提取结果越准确。

---

## 02 规则库说明

生命周期提取阶段的产物是一套污点分析规则库，用于下一阶段静态检测“敏感数据自来源流向危险操作”的隐私泄露类漏洞。

| 规则文件 | 说明 |
| --- | --- |
| `ohos_sources.json` | 污点源：标记引入敏感数据的 API（返回值或回调参数被污染） |
| `ohos_sinks.json` | 污点汇：标记危险操作类 API，污点数据流入即判定为漏洞 |
| `ohos_sanitizers.json` | 净化器：调用后污点被清除的函数（如 sanitizeString） |
| `ohos_transfers.json` | 传递规则：定义污点经函数调用的传递方式（如 substring 的 receiver 污染返回值） |
| `ohos_lifecycle_model.json` | 生命周期状态机：定义 UIAbility 合法状态迁移，支撑生命周期感知分析 |

**注意事项**

1. 上述 JSON 文件的内容均由大模型分析 ArkUI 官方文档获得；如发现错漏，可直接手动修改。
2. ArkUI 及业务代码中的内容均可配置至上述文件，实现检测规则定制。

---

## 03 使用流程 · 静态分析

1. **源码接入**：将项目源码置于 `openharmony/arkcompiler/runtime_core/libark_defect_scan_aux` 目录
   - // 项目编译依赖 OpenHarmony 编译框架
2. **编译与准备**：编译 `taint_test`，准备待分析的 `modules.abc`，并选定通过校验的规则目录
   - // 完成静态分析工具与业务项目编译
3. **执行分析**：使用 `--analysis-mode=full` 执行全量分析，并通过 `--report-json` 保存结果
   - // `taint_test modules.abc include/taint_analyzer/rules --analysis-mode=full --report-json=report.json`
4. **调用关系导出**：需要检查调用关系时，使用 `cg_test` 导出 DOT 文件
   - // 导出全局调用关系，便于可视化分析

**注意事项**

1. 项目编译依赖 OpenHarmony 编译框架，环境搭建难度较大，建议借助 AI 工具辅助完成。
2. OpenHarmony 版本须与 .abc 文件版本匹配，方可正常执行分析。
3. 完整使用流程详见《代码使用指导》文档。

---

## 04 检测能力与规则扩展

当前已支持以下五类污点检测规则，覆盖隐私、日志、文件、网络及不可信输入等典型风险场景：

- `PRIVACY_LEAK`
- `LOG_LEAK`
- `FILE_LEAK`
- `NETWORK_LEAK`
- `UNTRUSTED_INPUT`

规则扩展方式：在 `ohos_sinks.json` 中补充对应 sink 模型，即可完成新规则接入，格式如下：

```
{
   "module": "*",
   "className": "",
   "functionName": "executeJsInWeb",
   "taintedParam": -1,
   "vulnerabilityType": "TEST_SINK",
   "severity": 1,
   "description": "test sink(x) from example2/index.ts"
   }
```

> functionName 既可以是 ArkUI 框架中的函数，也可以是业务代码中的函数。

---

## 05 部署建议

1. **生命周期提取建议**：建议针对 ArkUI 官方文档大版本执行提取，小版本更新可人工分析并手动修改配置信息。例如：业务代码基于 `OpenHarmony-v6.0-Release` 编写，则提取同版本文档中的框架信息。
2. **提取质量保障**：选用推理能力较强的模型执行生命周期信息提取，并对提取结果进行人工复核；识别有误的信息可通过编辑 JSON 文件直接修正（当前模型识别信息与人工补充信息尚未解耦）。
3. **版本匹配校验**：扫描前需确认业务代码底层依赖版本，若 `taint_test` 与 `.abc` 文件版本不匹配，将无法执行扫描。
4. **集成方式选择**：当前规则采用可配置形式，与 CodeCheck 平台的规则管理机制尚不匹配，建议暂不上线 CodeCheck 平台；可作为本地工具使用，或集成至业务流水线。
5. **分析能力复用**：项目构建的全局调用链可通过 `cg_test` 导出，供其他工具复用。
