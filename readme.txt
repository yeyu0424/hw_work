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
	
第1页“配置信息只有管理员能改”改为“配置信息只有管理员能改，内容可信”；
第7页“order-log.md”改为“config-checker.md”，“检查订单日志中的手机号是否已脱敏”改为“从配置文件中获取到的信息需要经过安全校验才能使用”，同步修改字幕；
将/Users/jtt/Desktop中的三张图片按顺序插入视频中第八页和第九页中间，分别使用如下字幕：
	支持按全仓、文件、补丁、commit、区间、工作区变化六种范围进行检视。
	对于影响告警合理性的关键信息，优先从知识库加载；若知识库中不存在，则向用户确认。
	展示已确认的告警信息，并将用户反馈总结后写入知识库，供后续检视复用。
	
	
<section id="p1" data-start="0" aria-label="1 · 缺少确认  /  示例">
  <article class="slide compare warm">
    <header>
      <span class="brand"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#logo"/></svg>Co-Review</span>
      缺少确认  /  示例
      <span class="counter mono">
        
        01 / 12
        <a href="#p2" aria-label="下一页">›</a>
      </span>
    </header>
    <h3>代码检视缺少业务信息场景中，<span class="coral">先澄清再判断 OR 通过假设给结论？</span></h3>
    <div class="grid">
      <div>
        <h3 class="lime"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#person"/></svg>人工检视</h3>
        <div class="box"><div class="label lime">检视人</div>配置文件内容是否可信？</div>
        <div class="box reply"><div class="label purple">代码提交者</div>不可信，普通用户可修改。</div>
      </div>
      <div>
        <h3 class="coral"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#bot"/></svg>AI 检视</h3>
        <div class="box assume"><div class="label coral">未经确认的假设</div>配置文件仅限管理员修改，内容可信。</div>
        <div class="box row risk"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#warn"/></svg><div><div class="label">漏报</div>普通用户可修改配置，存在风险</div></div>
      </div>
    </div>
    <footer class="caption">缺少业务信息时，如何检视代码呢？假设的信息可能导致漏报。</footer>
    <nav aria-label="跳转到指定页">
      <a href="#p1" title="1 · 缺少确认  /  示例" aria-current="page"></a>
      <a href="#p2" title="2 · 缺少记忆  /  示例" ></a>
      <a href="#p3" title="3 · 代码检视" ></a>
      <a href="#p4" title="4 · 及时确认  /  示例" ></a>
      <a href="#p5" title="5 · 经验复用  /  示例" ></a>
      <a href="#p6" title="6 · 内置规则" ></a>
      <a href="#p7" title="7 · 技能目录" ></a>
      <a href="#p8" title="8 · 安装流程" ></a>
      <a href="#p9" title="9 · 检视范围" ></a>
      <a href="#p10" title="10 · 知识库与问答" ></a>
      <a href="#p11" title="11 · 告警与反馈" ></a>
      <a href="#p12" title="12 · 开始检视" ></a>
    </nav>
  </article>
</section>

<section id="p2" data-start="5.5" aria-label="2 · 缺少记忆  /  示例">
  <article class="slide repeat warm">
    <header>
      <span class="brand"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#logo"/></svg>Co-Review</span>
      缺少记忆  /  示例
      <span class="counter mono">
        <a href="#p1" aria-label="上一页">‹</a>
        02 / 12
        <a href="#p3" aria-label="下一页">›</a>
      </span>
    </header>
    <div class="grid body">
      <div>
        <div class="mono dim">NEXT REVIEW</div>
        <h2>下一次检视</h2>
        <h1>AI 检视 <span class="coral">不记得<br>上次的回答。</span></h1>
      </div>
      <div>
        <h3 class="lime"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#person"/></svg>人工检视</h3>
        <div class="box"><div class="label lime"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#tick"/></svg>记得上次确认的信息</div>配置文件内容不可信。</div>
        <h3 class="coral"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#bot"/></svg>AI 检视</h3>
        <div class="box assume"><div class="label coral"><svg aria-hidden="true" class="" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#missing"/></svg>没有上轮记忆</div>配置文件内容是否可信？</div>
      </div>
    </div>
    <footer class="caption">配置文件内容不可信。AI 没记住，重复提问。</footer>
    <nav aria-label="跳转到指定页">
      <a href="#p1" title="1 · 缺少确认  /  示例" class="past"></a>
      <a href="#p2" title="2 · 缺少记忆  /  示例" aria-current="page"></a>
      <a href="#p3" title="3 · 代码检视" ></a>
      <a href="#p4" title="4 · 及时确认  /  示例" ></a>
      <a href="#p5" title="5 · 经验复用  /  示例" ></a>
      <a href="#p6" title="6 · 内置规则" ></a>
      <a href="#p7" title="7 · 技能目录" ></a>
      <a href="#p8" title="8 · 安装流程" ></a>
      <a href="#p9" title="9 · 检视范围" ></a>
      <a href="#p10" title="10 · 知识库与问答" ></a>
      <a href="#p11" title="11 · 告警与反馈" ></a>
      <a href="#p12" title="12 · 开始检视" ></a>
    </nav>
  </article>
</section>