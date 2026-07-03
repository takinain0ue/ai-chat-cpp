#pragma once
#include <string>
#include <sstream>
#include "http_server.h"
#include "chat_engine.h"
#include "config.h"
#include "terminal.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// ─── 内嵌 Web 前端 HTML ──────────────────────────────────────────────────────
inline const char* web_ui_html() {
    return R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Chat</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;background:#000;color:#ddd;height:100vh;display:flex;overflow:hidden}
.sidebar{width:270px;background:#111;padding:16px;display:flex;flex-direction:column;border-right:1px solid #222;overflow-y:auto}
.sidebar h2{color:#e94560;font-size:16px;margin-bottom:16px;text-align:center;letter-spacing:1px}
.sidebar label{font-size:11px;color:#777;margin:10px 0 3px;display:block;text-transform:uppercase;letter-spacing:.5px}
.sidebar input,.sidebar select,.sidebar textarea{width:100%;padding:7px 10px;border:1px solid #333;border-radius:6px;background:#1a1a1a;color:#ccc;font-size:13px;outline:none;margin-bottom:6px;transition:border-color .2s}
.sidebar textarea{resize:vertical;height:50px;font-family:inherit}
.sidebar input:focus,.sidebar select:focus,.sidebar textarea:focus{border-color:#e94560}
.sidebar .divider{border-top:1px solid #222;margin:12px 0}

/* Toggle buttons */
.toggle-row{display:flex;gap:8px;margin-bottom:8px}
.toggle-btn{flex:1;padding:8px 6px;border:1px solid #333;border-radius:6px;background:#1a1a1a;color:#666;font-size:12px;cursor:pointer;text-align:center;transition:all .2s;white-space:nowrap}
.toggle-btn:hover:not(.disabled){border-color:#555;color:#aaa}
.toggle-btn.active{background:#e94560;border-color:#e94560;color:#fff}
.toggle-btn.disabled{opacity:0.35;cursor:not-allowed;background:#111}
.toggle-btn .icon{display:block;font-size:16px;margin-bottom:2px}

.sidebar button{width:100%;padding:10px;margin-top:6px;border:none;border-radius:6px;background:#e94560;color:#fff;font-size:13px;cursor:pointer;transition:background .2s}
.sidebar button:hover{background:#c73650}
.sidebar button.secondary{background:#222;color:#999}
.sidebar button.secondary:hover{background:#333;color:#ccc}
.sidebar .stats{font-size:11px;color:#444;margin-top:auto;text-align:center;padding-top:8px}

.main{flex:1;display:flex;flex-direction:column;min-width:0}
.header{background:rgba(17,17,17,0.92);padding:10px 20px;border-bottom:1px solid #222;display:flex;align-items:center;gap:10px;flex-shrink:0;backdrop-filter:blur(4px)}
.header .dot{width:8px;height:8px;border-radius:50%;background:#00ff88;flex-shrink:0}
.header span{font-size:13px;color:#777;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}

.chat{flex:1;overflow-y:auto;padding:20px;display:flex;flex-direction:column;gap:14px;background:transparent}
.chat::-webkit-scrollbar{width:4px}
.chat::-webkit-scrollbar-thumb{background:#333;border-radius:2px}
.chat::-webkit-scrollbar-track{background:#000}

.token-info{font-size:11px;color:#444;text-align:center;padding:4px 0;border-top:1px solid #111;flex-shrink:0}

.msg{max-width:82%;padding:12px 16px;border-radius:12px;line-height:1.65;font-size:14px;word-break:break-word}
.msg.user{align-self:flex-end;background:#e94560;color:#fff;border-bottom-right-radius:4px}
.msg.ai{align-self:flex-start;background:#111;border:1px solid #222;color:#ccc;border-bottom-left-radius:4px}
.msg.reasoning{align-self:flex-start;background:#0a0a0a;border:1px solid #1a1a2e;color:#888;font-size:12px;font-style:italic;border-left:3px solid #e94560;border-radius:4px 12px 12px 4px;margin-bottom:4px}
.msg.error{align-self:center;background:#1a0000;border:1px solid #3a0000;color:#ff6b6b;font-size:13px;max-width:90%}
.msg .loading{display:inline-block;width:7px;height:7px;border-radius:50%;background:#e94560;animation:pulse 1.2s infinite;margin-right:3px}
.msg .loading:nth-child(2){animation-delay:.2s}
.msg .loading:nth-child(3){animation-delay:.4s}
@keyframes pulse{0%,80%,100%{opacity:.3}40%{opacity:1}}

/* ── Markdown 表格 ── */
.msg table{width:100%;border-collapse:collapse;margin:8px 0;font-size:13px}
.msg th{background:#1a1a1a;color:#e94560;padding:8px 12px;text-align:left;font-weight:600;border:1px solid #333}
.msg td{padding:6px 12px;border:1px solid #2a2a2a;background:#0d0d0d}
.msg tr:hover td{background:#151515}
.msg table code{font-size:12px}

/* ── Markdown 代码块 ── */
.msg pre{background:#0a0a0a;border:1px solid #2a2a2a;border-radius:8px;padding:14px 16px;margin:8px 0;overflow-x:auto;position:relative;font-family:'JetBrains Mono','Fira Code','Cascadia Code',Consolas,monospace;font-size:13px;line-height:1.55}
.msg pre code{color:#c8d6e5;background:none;padding:0;font-size:13px}
.msg pre .code-lang{position:absolute;top:0;right:0;padding:3px 10px;font-size:10px;color:#555;background:#1a1a1a;border-radius:0 8px 0 6px;text-transform:uppercase;letter-spacing:.5px}
.msg .copy-btn{position:absolute;top:4px;right:4px;padding:3px 8px;font-size:10px;background:#1a1a1a;color:#666;border:1px solid #333;border-radius:4px;cursor:pointer;transition:all .2s;opacity:0}
.msg pre:hover .copy-btn{opacity:1}
.msg .copy-btn:hover{background:#e94560;color:#fff;border-color:#e94560}
.msg .copy-btn.copied{background:#00c853;color:#fff;border-color:#00c853}

/* ── Markdown 内联元素 ── */
.msg p{margin:4px 0}
.msg p:first-child{margin-top:0}
.msg p:last-child{margin-bottom:0}
.msg :not(pre)>code{background:#1a1a1a;color:#e94560;padding:2px 6px;border-radius:4px;font-size:13px;font-family:'JetBrains Mono','Fira Code',Consolas,monospace}
.msg strong{color:#fff;font-weight:600}
.msg em{color:#ccc}
.msg h1,.msg h2,.msg h3,.msg h4{color:#fff;margin:8px 0 4px;font-weight:600}
.msg h1{font-size:18px;border-bottom:1px solid #333;padding-bottom:4px}
.msg h2{font-size:16px;border-bottom:1px solid #2a2a2a;padding-bottom:4px}
.msg h3{font-size:14px}
.msg h4{font-size:13px;color:#aaa}
.msg a{color:#e94560;text-decoration:none}
.msg a:hover{text-decoration:underline}
.msg ul,.msg ol{padding-left:20px;margin:4px 0}
.msg li{margin:2px 0}
.msg hr{border:none;border-top:1px solid #2a2a2a;margin:10px 0}
.msg blockquote{border-left:3px solid #e94560;padding:4px 12px;margin:6px 0;color:#999;background:rgba(233,69,96,0.05);border-radius:0 4px 4px 0}

.input-area{padding:14px 20px;background:rgba(17,17,17,0.92);border-top:1px solid #222;display:flex;gap:10px;flex-shrink:0;backdrop-filter:blur(4px)}
.input-area textarea{flex:1;padding:10px 12px;border:1px solid #333;border-radius:8px;background:#1a1a1a;color:#ccc;font-size:14px;resize:none;outline:none;font-family:inherit;min-height:42px;max-height:120px}
.input-area textarea:focus{border-color:#e94560}
.input-area textarea::placeholder{color:#555}
.input-area button{padding:0 22px;border:none;border-radius:8px;background:#e94560;color:#fff;font-size:14px;cursor:pointer;transition:background .2s;white-space:nowrap;font-weight:600}
.input-area button:hover{background:#c73650}
.input-area button:disabled{background:#1a1a1a;color:#444;cursor:not-allowed}
.input-area #retryBtn{padding:0 14px;background:#222;color:#888;font-size:18px;font-weight:400}
.input-area #retryBtn:hover{background:#333;color:#e94560}
.input-area #retryBtn:disabled{background:#1a1a1a;color:#444}

.toast{position:fixed;top:20px;right:20px;padding:10px 20px;border-radius:8px;font-size:13px;z-index:100;animation:slideIn .3s}
.toast.success{background:#00c853;color:#fff}
.toast.error{background:#ff1744;color:#fff}
@keyframes slideIn{from{transform:translateX(100px);opacity:0}to{transform:translateX(0);opacity:1}}

.capability-badge{display:inline-block;font-size:10px;padding:2px 6px;border-radius:3px;margin-left:6px;vertical-align:middle}
.capability-badge.search{background:#0a3a1a;color:#4caf50;border:1px solid #1a5a2a}
.capability-badge.think{background:#1a1a3a;color:#7c8aff;border:1px solid #2a2a5a}

.model-row{display:flex;gap:4px;margin-bottom:6px}
.model-row select{flex:1;margin-bottom:0}
.model-row .refresh-btn{width:32px;height:32px;padding:0;border:1px solid #333;border-radius:6px;background:#1a1a1a;color:#777;font-size:16px;cursor:pointer;transition:all .2s;display:flex;align-items:center;justify-content:center;flex-shrink:0}
.model-row .refresh-btn:hover{border-color:#e94560;color:#e94560}
.model-row .refresh-btn.loading{animation:spin .8s linear infinite;color:#e94560}
@keyframes spin{to{transform:rotate(360deg)}}

.bg-upload{margin-top:8px}
.bg-upload .bg-preview{width:100%;height:60px;border-radius:6px;border:1px dashed #333;background:#0a0a0a;display:flex;align-items:center;justify-content:center;font-size:11px;color:#555;cursor:pointer;transition:all .2s;overflow:hidden;background-size:cover;background-position:center;margin-bottom:6px;position:relative}
.bg-upload .bg-preview:hover{border-color:#e94560;color:#e94560}
.bg-upload .bg-preview.has-bg{border-style:solid;border-color:#222}
.bg-upload .bg-preview .overlay{position:absolute;inset:0;background:rgba(0,0,0,0.5);display:flex;align-items:center;justify-content:center;opacity:0;transition:opacity .2s;font-size:11px;color:#fff}
.bg-upload .bg-preview:hover .overlay{opacity:1}
.bg-upload .bg-actions{display:flex;gap:4px}
.bg-upload .bg-actions button{flex:1;padding:5px;font-size:11px;margin-top:0}

/* ── 对话历史列表 ── */
.history-list{flex:1;overflow-y:auto;margin:0 -16px;padding:0 16px;min-height:0}
.history-list::-webkit-scrollbar{width:3px}
.history-list::-webkit-scrollbar-thumb{background:#333;border-radius:2px}
.history-item{display:flex;align-items:center;padding:8px 10px;margin:2px 0;border-radius:6px;cursor:pointer;transition:background .15s;font-size:13px;color:#999;gap:6px;position:relative}
.history-item:hover{background:#1a1a1a;color:#ccc}
.history-item.active{background:#1a1a1a;color:#fff;border-left:2px solid #e94560;padding-left:8px}
.history-item .title{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:12px}
.history-item .del-btn{display:none;width:18px;height:18px;border-radius:3px;border:none;background:transparent;color:#555;font-size:12px;cursor:pointer;flex-shrink:0;line-height:18px;text-align:center;padding:0}
.history-item:hover .del-btn{display:block}
.history-item .del-btn:hover{background:#e94560;color:#fff}
.history-item .date{font-size:10px;color:#444;flex-shrink:0}

/* ── 设置面板 ── */
.settings-toggle{display:flex;align-items:center;gap:6px;padding:8px 10px;border-radius:6px;cursor:pointer;font-size:13px;color:#777;transition:all .2s;margin-top:4px}
.settings-toggle:hover{background:#1a1a1a;color:#ccc}
.settings-toggle .arrow{transition:transform .2s;font-size:10px}
.settings-toggle.open .arrow{transform:rotate(90deg)}
.settings-panel{display:none;overflow-y:auto;max-height:50vh;padding-bottom:8px}
.settings-panel.open{display:block}
.settings-panel label{font-size:11px;color:#777;margin:8px 0 3px;display:block;text-transform:uppercase;letter-spacing:.5px}
.settings-panel input,.settings-panel select,.settings-panel textarea{width:100%;padding:6px 8px;border:1px solid #333;border-radius:6px;background:#1a1a1a;color:#ccc;font-size:12px;outline:none;margin-bottom:4px;transition:border-color .2s}
.settings-panel textarea{resize:vertical;height:45px;font-family:inherit}
.settings-panel input:focus,.settings-panel select:focus,.settings-panel textarea:focus{border-color:#e94560}

@media(max-width:768px){.sidebar{display:none}}
</style>
</head>
<body>
<div class="sidebar">
  <button onclick="newConversation()">+ 新建对话</button>
  <div class="history-list" id="historyList"></div>
  <div class="divider"></div>
  <div class="settings-toggle" id="settingsToggle" onclick="toggleSettings()">
    <span class="arrow">&#9654;</span> 设置
  </div>
  <div class="settings-panel" id="settingsPanel">
    <label>API Key</label>
    <input type="password" id="apiKey" placeholder="sk-..." onchange="autoApply()">
    <label>Base URL</label>
    <input type="text" id="baseUrl" placeholder="https://api.openai.com/v1" onchange="autoApply()">
    <label>模型</label>
    <div class="model-row">
      <select id="model" onchange="onModelChange()">
        <option value="">加载中...</option>
      </select>
      <button class="refresh-btn" id="refreshBtn" onclick="refreshModels()" title="从 API 获取模型列表">&#x21BB;</button>
    </div>
    <div id="capabilityTags" style="margin-bottom:6px;min-height:18px"></div>

    <div class="toggle-row">
      <div class="toggle-btn disabled" id="searchBtn" onclick="toggleSearch()">
        <span class="icon">&#x1F50D;</span>联网搜索
      </div>
      <div class="toggle-btn disabled" id="thinkBtn" onclick="toggleThink()">
        <span class="icon">&#x1F9E0;</span>深度思考
      </div>
    </div>

    <label>Temperature <span style="color:#e94560" id="tempVal">0.7</span></label>
    <input type="range" id="temperature" min="0" max="2" step="0.1" value="0.7" oninput="onTempChange()" onchange="autoApply()">
    <label>Max Tokens</label>
    <input type="number" id="maxTokens" value="4096" min="1" max="128000" onchange="autoApply()">
    <label>System Prompt</label>
    <textarea id="systemPrompt" placeholder="You are a helpful assistant." onchange="autoApply()"></textarea>
    <div class="divider"></div>
    <div class="bg-upload">
      <label>自定义背景</label>
      <div class="bg-preview" id="bgPreview" onclick="$('bgFileInput').click()" title="点击上传背景图片">
        <span id="bgPlaceholder">点击上传图片</span>
        <div class="overlay">点击更换</div>
      </div>
      <input type="file" id="bgFileInput" accept="image/*" style="display:none" onchange="onBgFileSelected(event)">
      <div class="bg-actions">
        <button class="secondary" onclick="$('bgFileInput').click()">选择图片</button>
        <button class="secondary" onclick="resetBackground()">恢复默认</button>
      </div>
    </div>
    <button class="secondary" onclick="resetChat()">重置当前对话</button>
  </div>
  <div class="stats" id="stats">就绪</div>
</div>
<div class="main">
  <div class="header">
    <div class="dot" id="statusDot"></div>
    <span id="headerInfo">正在连接...</span>
  </div>
  <div class="chat" id="chatBox">
    <div class="msg ai">欢迎使用 AI Chat！请在左侧配置 API 信息，然后开始对话。</div>
  </div>
  <div class="token-info" id="tokenInfo">预估 token: --</div>
  <div class="input-area">
    <textarea id="userInput" placeholder="输入消息... (Enter 发送, Shift+Enter 换行)" rows="1"></textarea>
    <button id="retryBtn" onclick="retryLastMessage()" title="重试上一条消息">&#x21BA;</button>
    <button id="sendBtn" onclick="sendMessage()">发送</button>
  </div>
</div>
<div id="toastBox"></div>
<script>
const $=id=>document.getElementById(id);
let isLoading=false,searchOn=false,thinkOn=false,searchSupported=false,thinkSupported=false;

// 默认模型列表（API 获取失败时使用）
const DEFAULT_MODELS=['gpt-4o','gpt-4-turbo','gpt-3.5-turbo','deepseek-chat','deepseek-reasoner','deepseek-r1','o1','o3-mini','llama3','qwen-plus','glm-4'];

// ── 从 API 获取模型列表 ──
async function fetchModels(){
  let sel=$('model'),btn=$('refreshBtn'),current=sel.value;
  btn.classList.add('loading');
  try{
    let r=await fetch('/api/models');
    let data=await r.json();
    let models=data.models||[];
    if(models.length){
      sel.innerHTML='';
      models.forEach(m=>{
        let opt=document.createElement('option');
        opt.value=m;opt.textContent=m;
        sel.appendChild(opt);
      });
      if(current&&models.includes(current))sel.value=current;
      else if(models.length)sel.value=models[0];
      toast('已加载 '+models.length+' 个模型','success');
    }else{
      populateFallback(current);
    }
  }catch(e){
    populateFallback(current);
  }
  btn.classList.remove('loading');
  onModelChange();
}

function populateFallback(current){
  let sel=$('model');
  sel.innerHTML='';
  DEFAULT_MODELS.forEach(m=>{
    let opt=document.createElement('option');
    opt.value=m;opt.textContent=m;
    sel.appendChild(opt);
  });
  if(current&&DEFAULT_MODELS.includes(current))sel.value=current;
  else if(DEFAULT_MODELS.length)sel.value=DEFAULT_MODELS[0];
  toast('使用默认模型列表','error');
}

function refreshModels(){fetchModels()}

// ── Markdown 渲染 ──
function renderMarkdown(text){
  if(!text)return '';
  let html=text;

  // 1. 转义 HTML 特殊字符（在代码块外）
  // 2. 提取代码块，用占位符替换
  let codeBlocks=[];
  html=html.replace(/```(\w*)\n([\s\S]*?)```/g,(_,lang,code)=>{
    let escaped=code.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    let langTag=lang?'<span class="code-lang">'+lang+'</span>':'';
    let copyBtn='<button class="copy-btn" onclick="copyCode(this)">复制</button>';
    codeBlocks.push(langTag+copyBtn+escaped);
    return '\x00CODE'+ (codeBlocks.length-1) +'\x00';
  });

  // 3. 提取表格，用占位符替换
  let tables=[];
  html=html.replace(/\n(\|.+\|)\n\|[-:\s|]+\|\n((?:\|.+\|\n?)+)/g,(_,header,rows)=>{
    let hcells=header.split('|').filter(c=>c.trim()).map(c=>'<th>'+c.trim()+'</th>').join('');
    let rhtml=rows.trim().split('\n').map(r=>{
      let cells=r.split('|').filter(c=>c.trim()).map(c=>'<td>'+c.trim()+'</td>').join('');
      return '<tr>'+cells+'</tr>';
    }).join('');
    tables.push('<table><thead><tr>'+hcells+'</tr></thead><tbody>'+rhtml+'</tbody></table>');
    return '\x00TABLE'+ (tables.length-1) +'\x00';
  });

  // 4. HTML 转义（非代码块/表格内容）
  html=html.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');

  // 5. 恢复代码块和表格
  html=html.replace(/\x00CODE(\d+)\x00/g,(_,i)=>'<pre>'+codeBlocks[+i]+'</pre>');
  html=html.replace(/\x00TABLE(\d+)\x00/g,(_,i)=>tables[+i]);

  // 6. 块级元素
  html=html.replace(/^### (.+)$/gm,'<h3>$1</h3>');
  html=html.replace(/^## (.+)$/gm,'<h2>$1</h2>');
  html=html.replace(/^# (.+)$/gm,'<h1>$1</h1>');
  html=html.replace(/^> (.+)$/gm,'<blockquote>$1</blockquote>');
  html=html.replace(/^---$/gm,'<hr>');
  
  // 无序列表
  html=html.replace(/^[\-\*] (.+)$/gm,'<li>$1</li>');
  html=html.replace(/(<li>.*<\/li>\n?)+/g,'<ul>$&</ul>');
  
  // 有序列表
  html=html.replace(/^\d+\. (.+)$/gm,'<li>$1</li>');

  // 7. 段落
  html=html.split(/\n\n+/).map(block=>{
    block=block.trim();
    if(!block)return '';
    if(block.startsWith('<'))return block;
    return '<p>'+block.replace(/\n/g,'<br>')+'</p>';
  }).join('');

  // 8. 内联元素
  html=html.replace(/\*\*(.+?)\*\*/g,'<strong>$1</strong>');
  html=html.replace(/\*(.+?)\*/g,'<em>$1</em>');
  html=html.replace(/`([^`]+)`/g,'<code>$1</code>');
  html=html.replace(/\[([^\]]+)\]\(([^)]+)\)/g,'<a href="$2" target="_blank">$1</a>');

  return html;
}

function copyCode(btn){
  let code=btn.parentElement.textContent.replace(/^复制/,'').replace(/^[A-Za-z]+/,'').trim();
  navigator.clipboard.writeText(code).then(()=>{
    btn.textContent='已复制';
    btn.classList.add('copied');
    setTimeout(()=>{btn.textContent='复制';btn.classList.remove('copied')},2000);
  });
}

// ── 设置面板切换 ──
function toggleSettings(){
  let panel=$('settingsPanel'),toggle=$('settingsToggle');
  panel.classList.toggle('open');
  toggle.classList.toggle('open');
}

// ── 对话历史管理 ──
let currentConvId=null;
const STORAGE_KEY='ai_chat_convs';

function getConversations(){
  try{return JSON.parse(localStorage.getItem(STORAGE_KEY)||'[]')}catch(e){return[]}
}
function setConversations(convs){localStorage.setItem(STORAGE_KEY,JSON.stringify(convs))}

function newConversation(){
  let id='conv_'+Date.now();
  let conv={id,title:'新对话',created:Date.now(),messages:[]};
  let convs=getConversations();
  convs.unshift(conv);
  setConversations(convs);
  switchTo(id);
  renderHistoryList();
  toast('已创建新对话','success');
}

function saveCurrentConversation(){
  if(!currentConvId)return;
  let msgs=[];
  document.querySelectorAll('#chatBox .msg').forEach(el=>{
    if(el.classList.contains('user'))msgs.push({role:'user',content:el.textContent});
    if(el.classList.contains('ai'))msgs.push({role:'assistant',content:el.textContent});
    if(el.classList.contains('reasoning'))msgs.push({role:'reasoning',content:el.textContent});
  });
  if(!msgs.length)return;
  let convs=getConversations();
  let conv=convs.find(c=>c.id===currentConvId);
  if(conv){
    conv.messages=msgs;
    conv.title=msgs.find(m=>m.role==='user')?.content.slice(0,30)||'新对话';
    conv.updated=Date.now();
    // 保留已有摘要，不清空
    setConversations(convs);
  }
}

function switchTo(id){
  if(currentConvId===id)return;
  saveCurrentConversation();
  currentConvId=id;
  let convs=getConversations();
  let conv=convs.find(c=>c.id===id);
  if(!conv)return;
  let box=$('chatBox');
  box.innerHTML='';
  if(!conv.messages.length){
    box.innerHTML='<div class="msg ai">开始新对话</div>';
  }else{
    conv.messages.forEach(m=>{
      if(m.role==='reasoning')addMessage('reasoning',m.content);
      else addMessage(m.role==='user'?'user':'ai',m.content);
    });
  }
  renderHistoryList();
  updateTokens();
}

function deleteConversation(id,e){
  e.stopPropagation();
  if(!confirm('确定删除此对话？'))return;
  let convs=getConversations().filter(c=>c.id!==id);
  setConversations(convs);
  if(currentConvId===id){
    if(convs.length){switchTo(convs[0].id)}
    else{currentConvId=null;$('chatBox').innerHTML='<div class="msg ai">开始新对话</div>'}
  }
  renderHistoryList();
  toast('对话已删除','success');
}

function renderHistoryList(){
  let list=$('historyList'),convs=getConversations();
  list.innerHTML='';
  convs.sort((a,b)=>(b.updated||b.created)-(a.updated||a.created));
  convs.forEach(c=>{
    let div=document.createElement('div');
    div.className='history-item'+(c.id===currentConvId?' active':'');
    div.onclick=()=>switchTo(c.id);
    let title=document.createElement('span');
    title.className='title';
    title.textContent=c.summary||c.title||'新对话';
    let del=document.createElement('button');
    del.className='del-btn';
    del.textContent='×';
    del.onclick=e=>deleteConversation(c.id,e);
    div.appendChild(title);
    div.appendChild(del);
    list.appendChild(div);
  });
}

// ── 自动总结对话 ──
async function generateSummary(){
  if(!currentConvId)return;
  let convs=getConversations();
  let conv=convs.find(c=>c.id===currentConvId);
  if(!conv||conv.summary)return; // 已有摘要则跳过
  let msgs=conv.messages||[];
  let userMsg=msgs.find(m=>m.role==='user');
  let aiMsg=msgs.find(m=>m.role==='assistant');
  if(!userMsg||!aiMsg)return;
  try{
    let r=await fetch('/api/summarize',{
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:JSON.stringify({user_msg:userMsg.content,ai_reply:aiMsg.content})
    });
    let data=await r.json();
    if(data.summary){
      conv.summary=data.summary;
      setConversations(convs);
      renderHistoryList();
    }
  }catch(e){}
}

// ── 背景图片管理 ──
function onBgFileSelected(e){
  let file=e.target.files[0];
  if(!file)return;
  if(file.size>10*1024*1024){toast('图片不能超过 10MB','error');return}
  let reader=new FileReader();
  reader.onload=function(ev){
    let dataUrl=ev.target.result;
    applyBackground(dataUrl);
    toast('背景已更新','success');
  };
  reader.readAsDataURL(file);
}

function applyBackground(dataUrl){
  localStorage.setItem('ai_chat_bg',dataUrl);
  document.body.style.backgroundImage='url('+dataUrl+')';
  document.body.style.backgroundSize='cover';
  document.body.style.backgroundPosition='center';
  document.body.style.backgroundAttachment='fixed';
  updateBgPreview(dataUrl);
}

function resetBackground(){
  localStorage.removeItem('ai_chat_bg');
  document.body.style.backgroundImage='';
  document.body.style.backgroundSize='';
  document.body.style.backgroundPosition='';
  document.body.style.backgroundAttachment='';
  updateBgPreview(null);
  toast('背景已恢复默认','success');
}

function updateBgPreview(dataUrl){
  let preview=$('bgPreview'),placeholder=$('bgPlaceholder');
  if(dataUrl){
    preview.style.backgroundImage='url('+dataUrl+')';
    preview.classList.add('has-bg');
    placeholder.style.display='none';
  }else{
    preview.style.backgroundImage='';
    preview.classList.remove('has-bg');
    placeholder.style.display='';
  }
}

function loadBackground(){
  let saved=localStorage.getItem('ai_chat_bg');
  if(saved){
    applyBackground(saved);
    updateBgPreview(saved);
  }
}

// ── 更新 token 预估显示 ──
async function updateTokens(){
  try{
    let r=await fetch('/api/tokens');
    let d=await r.json();
    $('tokenInfo').textContent='预估 token: ~'+d.tokens;
  }catch(e){$('tokenInfo').textContent='预估 token: --'}
}

// ── 模型能力检测 ──
function detectCapabilities(model){
  let m=model.toLowerCase();
  searchSupported=/deepseek|qwen|glm|gpt-4|gpt-3/.test(m);
  thinkSupported=/reasoner|o1|o3|o4|deepseek-r1/.test(m);
  let tags='';
  if(searchSupported) tags+='<span class="capability-badge search">搜索</span>';
  if(thinkSupported) tags+='<span class="capability-badge think">思考</span>';
  $('capabilityTags').innerHTML=tags;
  updateToggleBtns();
}

function updateToggleBtns(){
  let sb=$('searchBtn'),tb=$('thinkBtn');
  if(searchSupported){sb.className='toggle-btn'+(searchOn?' active':'');sb.onclick=toggleSearch}
  else{sb.className='toggle-btn disabled';sb.onclick=null;searchOn=false}
  if(thinkSupported){tb.className='toggle-btn'+(thinkOn?' active':'');tb.onclick=toggleThink}
  else{tb.className='toggle-btn disabled';tb.onclick=null;thinkOn=false}
}

function toggleSearch(){searchOn=!searchOn;updateToggleBtns()}
function toggleThink(){thinkOn=!thinkOn;updateToggleBtns()}

function onModelChange(){
  detectCapabilities($('model').value);
  autoApply();
}

function onTempChange(){$('tempVal').textContent=$('temperature').value}

async function autoApply(){
  let cfg={
    api_key:$('apiKey').value,
    base_url:$('baseUrl').value,
    model:$('model').value,
    temperature:parseFloat($('temperature').value),
    max_tokens:parseInt($('maxTokens').value),
    system_prompt:$('systemPrompt').value,
    search:searchOn,think:thinkOn
  };
  try{
    let r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg)});
    if(r.ok){
      let d=await r.json();
      $('headerInfo').textContent='模型: '+cfg.model+' | '+cfg.base_url;
      $('stats').textContent='模型: '+cfg.model;
      $('statusDot').style.background='#00ff88';
      // 后端返回的 capabilities
      if(d.search_ok!=null)searchSupported=d.search_ok;
      if(d.think_ok!=null)thinkSupported=d.think_ok;
      updateToggleBtns();
    }
  }catch(e){}
}

// ── 初始化 ──
async function init(){
  loadBackground();
  // 加载对话历史
  let convs=getConversations();
  if(convs.length>0){
    currentConvId=convs[0].id;
  }else{
    let id='conv_'+Date.now();
    convs=[{id,title:'新对话',created:Date.now(),messages:[]}];
    setConversations(convs);
    currentConvId=id;
  }
  renderHistoryList();
  try{
    let r=await fetch('/api/config');
    let cfg=await r.json();
    $('apiKey').value=cfg.api_key||'';
    $('baseUrl').value=cfg.base_url||'https://api.openai.com/v1';
    $('temperature').value=cfg.temperature||0.7;
    $('tempVal').textContent=cfg.temperature||0.7;
    $('maxTokens').value=cfg.max_tokens||4096;
    $('systemPrompt').value=cfg.system_prompt||'You are a helpful assistant.';
    searchOn=cfg.search||false;
    thinkOn=cfg.think||false;
    $('headerInfo').textContent='模型: '+cfg.model+' | '+cfg.base_url;
    $('statusDot').style.background='#00ff88';
    $('stats').textContent='模型: '+cfg.model;

    // 从 API 获取模型列表，然后设置当前模型
    await fetchModels();
    if(cfg.model){
      let sel=$('model');
      // 如果当前模型在列表中，选中它；否则添加为选项
      let found=false;
      for(let i=0;i<sel.options.length;i++){
        if(sel.options[i].value===cfg.model){sel.value=cfg.model;found=true;break}
      }
      if(!found){
        let opt=document.createElement('option');
        opt.value=cfg.model;opt.textContent=cfg.model+' (当前)';
        sel.insertBefore(opt,sel.firstChild);
        sel.value=cfg.model;
      }
    }
    detectCapabilities($('model').value);
    updateToggleBtns();
    await loadHistory();
    updateTokens();
  }catch(e){
    $('headerInfo').textContent='无法连接后端服务';
    $('statusDot').style.background='#ff4444';
  }
}

async function loadHistory(){
  try{
    let convs=getConversations();
    let conv=convs.find(c=>c.id===currentConvId);
    let box=$('chatBox');
    box.innerHTML='';
    if(!conv||!conv.messages.length){
      box.innerHTML='<div class="msg ai">请在左侧「设置」中配置 API 信息，然后开始对话。</div>';
      return;
    }
    conv.messages.forEach(m=>{
      if(m.role==='reasoning')addMessage('reasoning',m.content);
      else addMessage(m.role==='user'?'user':'ai',m.content);
    });
  }catch(e){}
}

function addMessage(role,content){
  let box=$('chatBox');
  let div=document.createElement('div');
  div.className='msg '+role;
  if(role==='user'){
    div.textContent=content;
  }else{
    div.innerHTML=renderMarkdown(content);
  }
  box.appendChild(div);
  box.scrollTop=box.scrollHeight;
}

async function resetChat(){
  try{
    await fetch('/api/reset',{method:'POST'});
    $('chatBox').innerHTML='';
    // 清空当前对话消息
    if(currentConvId){
      let convs=getConversations();
      let conv=convs.find(c=>c.id===currentConvId);
      if(conv){conv.messages=[];conv.title='新对话';conv.summary=null;setConversations(convs)}
    }
    renderHistoryList();
    updateTokens();
    toast('对话已重置','success');
  }catch(e){toast('重置失败','error')}
}

async function sendMessage(){
  if(isLoading)return;
  let input=$('userInput').value.trim();
  if(!input)return;
  $('userInput').value='';
  $('userInput').style.height='auto';
  addMessage('user',input);
  let loadingDiv=document.createElement('div');
  loadingDiv.className='msg ai';
  loadingDiv.innerHTML='<span class="loading"></span><span class="loading"></span><span class="loading"></span>';
  $('chatBox').appendChild(loadingDiv);
  $('chatBox').scrollTop=$('chatBox').scrollHeight;
  isLoading=true;
  $('sendBtn').disabled=true;
  $('retryBtn').disabled=true;
  try{
    let r=await fetch('/api/chat',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({message:input,search:searchOn,think:thinkOn})});
    let data=await r.json();
    loadingDiv.remove();
    if(data.error){
      let errDiv=document.createElement('div');
      errDiv.className='msg error';
      errDiv.textContent='错误: '+data.error;
      $('chatBox').appendChild(errDiv);
    }else{
      if(data.reasoning)addMessage('reasoning',data.reasoning);
      addMessage('ai',data.reply);
      saveCurrentConversation();
      renderHistoryList();
      updateTokens();
      // 首次对话完成后自动生成摘要
      let convs=getConversations();
      let conv=convs.find(c=>c.id===currentConvId);
      if(conv&&conv.messages&&conv.messages.length<=2)generateSummary();
    }
  }catch(e){
    loadingDiv.remove();
    let errDiv=document.createElement('div');
    errDiv.className='msg error';
    errDiv.textContent='网络错误: 无法连接到服务器';
    $('chatBox').appendChild(errDiv);
  }
  isLoading=false;
  $('sendBtn').disabled=false;
  $('retryBtn').disabled=false;
  $('userInput').focus();
}

async function retryLastMessage(){
  if(isLoading)return;
  // 找到最后一条用户消息
  let msgs=$('chatBox').querySelectorAll('.msg');
  let lastUser=null;
  for(let i=msgs.length-1;i>=0;i--){
    if(msgs[i].classList.contains('user')){lastUser=msgs[i];break}
  }
  if(!lastUser){toast('没有可重试的消息','error');return}
  let lastText=lastUser.textContent;
  // 移除最后一条用户消息及之后的所有消息
  let el=lastUser;
  while(el){
    let next=el.nextSibling;
    el.remove();
    el=next;
  }
  // 重新发送
  addMessage('user',lastText);
  let loadingDiv=document.createElement('div');
  loadingDiv.className='msg ai';
  loadingDiv.innerHTML='<span class="loading"></span><span class="loading"></span><span class="loading"></span>';
  $('chatBox').appendChild(loadingDiv);
  $('chatBox').scrollTop=$('chatBox').scrollHeight;
  isLoading=true;
  $('sendBtn').disabled=true;
  $('retryBtn').disabled=true;
  try{
    let r=await fetch('/api/chat',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({message:lastText,search:searchOn,think:thinkOn})});
    let data=await r.json();
    loadingDiv.remove();
    if(data.error){
      let errDiv=document.createElement('div');
      errDiv.className='msg error';
      errDiv.textContent='错误: '+data.error;
      $('chatBox').appendChild(errDiv);
    }else{
      if(data.reasoning)addMessage('reasoning',data.reasoning);
      addMessage('ai',data.reply);
      saveCurrentConversation();
      renderHistoryList();
      updateTokens();
    }
  }catch(e){
    loadingDiv.remove();
    let errDiv=document.createElement('div');
    errDiv.className='msg error';
    errDiv.textContent='网络错误: 无法连接到服务器';
    $('chatBox').appendChild(errDiv);
  }
  isLoading=false;
  $('sendBtn').disabled=false;
  $('retryBtn').disabled=false;
}

function toast(msg,type){
  let div=document.createElement('div');
  div.className='toast '+type;
  div.textContent=msg;
  $('toastBox').appendChild(div);
  setTimeout(()=>div.remove(),2500);
}

$('userInput').addEventListener('keydown',e=>{
  if(e.key==='Enter'&&!e.shiftKey){e.preventDefault();sendMessage()}
});
$('userInput').addEventListener('input',function(){
  this.style.height='auto';
  this.style.height=Math.min(this.scrollHeight,120)+'px';
});

init();
</script>
</body>
</html>)HTML";
}

// ─── Web API 路由注册 ────────────────────────────────────────────────────────
inline void setup_web_routes(HttpServer& server, ChatEngine& engine, Config& cfg) {
    // 首页 — 返回 Web UI
    server.get("/", [](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.status = 200;
        resp.content_type = "text/html";
        resp.body = web_ui_html();
        return resp;
    });

    // 获取当前配置
    server.get("/api/config", [&cfg, &engine](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        json j;
        j["api_key"] = cfg.api_key.empty() ? "" : (cfg.api_key.substr(0, 8) + "..." + cfg.api_key.substr(cfg.api_key.size() > 4 ? cfg.api_key.size() - 4 : 0));
        j["base_url"] = cfg.base_url;
        j["model"] = cfg.model;
        j["temperature"] = cfg.temperature;
        j["max_tokens"] = cfg.max_tokens;
        j["system_prompt"] = cfg.system_prompt;
        j["max_history"] = cfg.max_history;
        j["search"] = engine.search_enabled();
        j["think"] = engine.thinking_enabled();
        auto cap = engine.capabilities();
        j["search_ok"] = cap.web_search;
        j["think_ok"] = cap.deep_thinking;
        resp.body = j.dump();
        return resp;
    });

    // 更新配置
    server.post("/api/config", [&cfg, &engine](const HttpRequest& req) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        try {
            auto j = json::parse(req.body);
            if (j.contains("api_key") && !j["api_key"].get<std::string>().empty()
                && j["api_key"].get<std::string>().find("...") == std::string::npos)
                cfg.api_key = j["api_key"].get<std::string>();
            if (j.contains("base_url")) cfg.base_url = normalize_base_url(j["base_url"].get<std::string>());
            if (j.contains("model")) cfg.model = j["model"].get<std::string>();
            if (j.contains("temperature")) cfg.temperature = j["temperature"].get<double>();
            if (j.contains("max_tokens")) cfg.max_tokens = j["max_tokens"].get<int>();
            if (j.contains("system_prompt")) cfg.system_prompt = j["system_prompt"].get<std::string>();
            if (j.contains("max_history")) cfg.max_history = j["max_history"].get<int>();
            if (j.contains("search")) engine.set_search(j["search"].get<bool>());
            if (j.contains("think")) engine.set_thinking(j["think"].get<bool>());
            engine.update_config(cfg);

            auto cap = engine.capabilities();
            json resp_j = {{"ok", true}, {"search_ok", cap.web_search}, {"think_ok", cap.deep_thinking}};
            resp.body = resp_j.dump();
        } catch (...) {
            resp.status = 400;
            resp.body = R"({"error":"Invalid JSON"})";
        }
        return resp;
    });

    // 发送消息
    server.post("/api/chat", [&cfg, &engine](const HttpRequest& req) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        if (!cfg.valid()) {
            resp.status = 400;
            resp.body = R"({"error":"请先配置 API Key"})";
            return resp;
        }
        try {
            auto j = json::parse(req.body);
            std::string msg = j.value("message", "");
            if (msg.empty()) {
                resp.body = R"({"error":"消息不能为空"})";
                return resp;
            }
            // 同步搜索/思考开关
            if (j.contains("search")) engine.set_search(j["search"].get<bool>());
            if (j.contains("think")) engine.set_thinking(j["think"].get<bool>());

            std::string reply = engine.chat(msg);

            // 提取 reasoning 内容（如果有）
            std::string reasoning;
            auto hist = engine.get_history();
            if (!hist.empty()) {
                auto& last = hist.back();
                if (!last.reasoning.empty()) reasoning = last.reasoning;
            }
            json reply_j = {{"reply", reply}};
            if (!reasoning.empty()) reply_j["reasoning"] = reasoning;
            resp.body = reply_j.dump();
        } catch (const std::exception& e) {
            resp.status = 500;
            resp.body = json{{"error", e.what()}}.dump();
        }
        return resp;
    });

    // 重置对话
    server.post("/api/reset", [&engine](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        engine.reset();
        resp.body = R"({"ok":true})";
        return resp;
    });

    // 获取对话历史
    server.get("/api/history", [&engine](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        json history = json::array();
        for (const auto& m : engine.get_history()) {
            json entry = {{"role", m.role}, {"content", m.content}};
            if (!m.reasoning.empty()) entry["reasoning"] = m.reasoning;
            history.push_back(entry);
        }
        resp.body = history.dump();
        return resp;
    });

    // 获取模型列表（从 API 提供商）
    server.get("/api/models", [&cfg, &engine](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        if (!cfg.valid()) {
            resp.body = R"({"models":[],"error":"请先配置 API Key"})";
            return resp;
        }
        auto models = engine.fetch_models();
        json j = {{"models", models}};
        resp.body = j.dump();
        return resp;
    });

    // 获取预估 token 使用量
    server.get("/api/tokens", [&engine](const HttpRequest&) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        size_t tokens = engine.estimate_tokens();
        resp.body = json{{"tokens", tokens}}.dump();
        return resp;
    });

    // 上传背景图片（接收 base64 数据）
    server.post("/api/upload/background", [](const HttpRequest& req) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        try {
            auto j = json::parse(req.body);
            std::string data_url = j.value("image", "");
            if (data_url.empty()) {
                resp.status = 400;
                resp.body = R"({"error":"No image data"})";
                return resp;
            }
            // 验证是 base64 data URL 格式
            if (data_url.find("data:image/") != 0) {
                resp.status = 400;
                resp.body = R"({"error":"Invalid image format"})";
                return resp;
            }
            resp.body = json{{"ok", true}, {"url", data_url}}.dump();
        } catch (...) {
            resp.status = 400;
            resp.body = R"({"error":"Invalid JSON"})";
        }
        return resp;
    });

    // 生成对话摘要
    server.post("/api/summarize", [&cfg, &engine](const HttpRequest& req) -> HttpResponse {
        HttpResponse resp;
        resp.content_type = "application/json";
        if (!cfg.valid()) {
            resp.status = 400;
            resp.body = R"({"error":"请先配置 API Key"})";
            return resp;
        }
        try {
            auto j = json::parse(req.body);
            std::string user_msg = j.value("user_msg", "");
            std::string ai_reply = j.value("ai_reply", "");
            if (user_msg.empty() || ai_reply.empty()) {
                resp.body = R"({"error":"缺少对话内容"})";
                return resp;
            }
            std::string summary = engine.summarize(user_msg, ai_reply);
            resp.body = json{{"summary", summary.empty() ? user_msg.substr(0, 30) : summary}}.dump();
        } catch (...) {
            resp.status = 500;
            resp.body = R"({"error":"总结失败"})";
        }
        return resp;
    });
}