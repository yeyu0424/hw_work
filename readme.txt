1. 传统 LLM 代码检视的痛点
	疑似风险过多：传统检视，committer会根据代码来提出问题，和开发者交流，但是ai检视会猜测或者默认一些事实，这样的信息是不准确的，会带来误报
	缺少业务知识：面向产品的业务代码，有很多的关键问题，都需要补充跨仓的信息才能正确识别
	检视经验难以沉淀：每次检视都从零开始，已确认的问题和踩过的坑反复出现。

2. Co-Review 简介
	Co-Review 是一个基于 iCode Workflow 的代码检视工具，具备以下特点：
	
	及时确认：检视过程中，对无法确定的信息及时与用户确认。
	经验自动沉淀：检视完成后，自动总结用户反馈中的知识沉淀与经验教训，并在后续检视中自动加载。
	内置19类checker，支持扩展：注入与内容类（6种），敏感信息类（6种），密码学类（6种），文件上传/下载类（1种），用户也可补充自定义checker
	

3.演示使用方法
	录屏演示（抽取几帧截图说明流程即可）
	检视命令页，已有知识加载页，用户确认页，风险报告页

4.获取及使用方式
	https://agent.huawei.com/ai/skills/co-review?tab=readme
	install流程
	skill目录介绍
	
	
1.修改第一页和第二页内容，重点突出以下AI检视痛点
	传统代码检视中，reviewer 可通过提问向 commiter 确认业务信息，避免基于假设判断；而 AI 检视会猜测或默认部分事实，容易产生误报。
	reviewer 能记住已确认的业务信息并在后续检视中复用，AI 则缺乏记忆，无法记录和延续这些业务信息。

2.使用下面的用例替换第四页和第五页中的用例（注意信息安全问题，必要的话可对函数名及参数名做脱敏处理）
	startFlinkJob 经 ShellUtils.execute(false，0，command) 启动 flink作业，shouldCheck=false 显式关闭了 ShellUtils的命令字符校验；
	命令由插件名、实例名、版本、jar 路径及 getFlinkConfigParams生成的运行参数(name，value)拼装（name 仅强制 -y 前缀，value 完全不校验），这些内容来自 plugin.xml 与plugin_run_param_config.json（后者可经/servhdp/v1/hdp-config-changed/plugin_run_param_config 在运行时更新）。执行流程Builder 拼接 argv、无 shell 解释，且参数名强制 -y 前缀、取值被 flink CLI当作选项值消费。以上场景中，是否可以将这些插件运行参数配置（plugin.xml 与plugin_run_param_config.json的内容）当作可信输入使用需要用户确认，这里确认的是配置内容的可信性，包括管理面填写或系统下发的内容是否满足预期约束，这些信息直接决定了当前场景是否存在命令注入风险

3.去除第九页中的第二张图片
	第二张图片删除
	第三张字幕改为”影响告警合理性的关键信息，先从知识库加载，没有的话，向用户确认“
	第四张字幕改为”确认告警信息展示，总结用户反馈信息写入知识库，以便后续检视时使用”