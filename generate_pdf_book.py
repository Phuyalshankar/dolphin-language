import os
import subprocess
import sys

html_content = """<!DOCTYPE html>
<html lang="ne">
<head>
<meta charset="UTF-8">
<title>Dolphin Language Full-Stack Master Tutorial Book (Zero to Hero)</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Fira+Code:wght@400;600&family=Inter:wght@300;400;600;700;800&family=Mukta:wght@300;400;600;700;800&display=swap');

  @page {
    size: A4;
    margin: 18mm 14mm 18mm 14mm;
    @bottom-right {
      content: counter(page);
    }
  }

  * {
    box-sizing: border-box;
    -webkit-print-color-adjust: exact;
    print-color-adjust: exact;
  }

  body {
    font-family: 'Mukta', 'Inter', 'Segoe UI', -apple-system, sans-serif;
    color: #1e293b;
    line-height: 1.6;
    font-size: 13pt;
    background: #ffffff;
    margin: 0;
    padding: 0;
  }

  /* Cover Page */
  .cover-page {
    page-break-before: always;
    page-break-after: always;
    min-height: 98vh;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    padding: 40px 20px;
    background: linear-gradient(135deg, #091e3a 0%, #0f3460 50%, #16213e 100%);
    color: #ffffff;
    border-radius: 12px;
  }

  .cover-header {
    border-bottom: 2px solid rgba(0, 242, 254, 0.4);
    padding-bottom: 20px;
  }

  .cover-badge {
    display: inline-block;
    background: rgba(0, 242, 254, 0.2);
    color: #00f2fe;
    padding: 6px 16px;
    border-radius: 20px;
    font-weight: 700;
    font-size: 11pt;
    letter-spacing: 1px;
    text-transform: uppercase;
    border: 1px solid rgba(0, 242, 254, 0.4);
  }

  .cover-title {
    font-size: 36pt;
    font-weight: 800;
    margin: 25px 0 10px 0;
    line-height: 1.15;
    background: linear-gradient(90deg, #00f2fe 0%, #4facfe 100%);
    -webkit-background-clip: text;
    -webkit-text-fill-color: transparent;
  }

  .cover-subtitle {
    font-size: 18pt;
    color: #94a3b8;
    font-weight: 400;
    margin-bottom: 20px;
  }

  .cover-features {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 15px;
    margin: 30px 0;
  }

  .feature-box {
    background: rgba(255, 255, 255, 0.05);
    border: 1px solid rgba(255, 255, 255, 0.1);
    padding: 16px;
    border-radius: 8px;
  }

  .feature-box h4 {
    margin: 0 0 5px 0;
    color: #38bdf8;
    font-size: 13pt;
  }

  .feature-box p {
    margin: 0;
    color: #cbd5e1;
    font-size: 10pt;
  }

  .cover-footer {
    border-top: 1px solid rgba(255, 255, 255, 0.15);
    padding-top: 20px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    color: #94a3b8;
    font-size: 10pt;
  }

  /* Table of Contents */
  .toc-page {
    page-break-before: always;
    page-break-after: always;
    padding: 20px 0;
  }

  .toc-title {
    font-size: 24pt;
    font-weight: 800;
    color: #0f172a;
    border-bottom: 3px solid #0284c7;
    padding-bottom: 10px;
    margin-bottom: 25px;
  }

  .toc-list {
    column-count: 2;
    column-gap: 30px;
    list-style: none;
    padding: 0;
    margin: 0;
  }

  .toc-item {
    break-inside: avoid;
    margin-bottom: 12px;
    padding: 8px 12px;
    background: #f8fafc;
    border-left: 4px solid #0284c7;
    border-radius: 0 6px 6px 0;
    font-size: 11pt;
  }

  .toc-number {
    font-weight: 800;
    color: #0284c7;
    margin-right: 6px;
  }

  /* Chapter Styling */
  .chapter {
    page-break-before: always;
    padding-top: 10px;
  }

  .chapter-header {
    border-bottom: 2px solid #e2e8f0;
    padding-bottom: 12px;
    margin-bottom: 20px;
  }

  .chapter-tag {
    font-size: 10pt;
    font-weight: 700;
    text-transform: uppercase;
    color: #0284c7;
    letter-spacing: 1px;
  }

  .chapter-title {
    font-size: 20pt;
    font-weight: 800;
    color: #0f172a;
    margin: 4px 0 0 0;
  }

  h2 {
    font-size: 15pt;
    color: #1e293b;
    margin-top: 24px;
    margin-bottom: 8px;
    border-bottom: 1px solid #e2e8f0;
    padding-bottom: 4px;
  }

  h3 {
    font-size: 13pt;
    color: #0369a1;
    margin-top: 18px;
    margin-bottom: 6px;
  }

  p {
    margin: 0 0 12px 0;
    text-align: justify;
  }

  ul, ol {
    margin: 0 0 14px 0;
    padding-left: 24px;
  }

  li {
    margin-bottom: 6px;
  }

  /* Code Block Styling */
  pre {
    background: #0f172a;
    color: #e2e8f0;
    padding: 14px 16px;
    border-radius: 8px;
    font-family: 'Fira Code', 'Courier New', monospace;
    font-size: 10pt;
    line-height: 1.45;
    overflow-x: auto;
    border: 1px solid #1e293b;
    margin: 12px 0 16px 0;
    box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1);
    page-break-inside: avoid;
  }

  code {
    font-family: 'Fira Code', 'Courier New', monospace;
    background: #f1f5f9;
    color: #0f172a;
    padding: 2px 6px;
    border-radius: 4px;
    font-size: 10.5pt;
  }

  pre code {
    background: transparent;
    color: inherit;
    padding: 0;
  }

  .comment { color: #64748b; font-style: italic; }
  .keyword { color: #f43f5e; font-weight: 600; }
  .string { color: #10b981; }
  .function { color: #38bdf8; font-weight: 600; }
  .number { color: #fbbf24; }
  .class { color: #a855f7; font-weight: 600; }

  /* Callout Boxes */
  .callout {
    padding: 14px 18px;
    border-radius: 8px;
    margin: 16px 0;
    page-break-inside: avoid;
    font-size: 11.5pt;
  }

  .callout-tip {
    background: #f0fdf4;
    border-left: 4px solid #22c55e;
    color: #166534;
  }

  .callout-info {
    background: #f0f9ff;
    border-left: 4px solid #0284c7;
    color: #075985;
  }

  .callout-warning {
    background: #fffbeb;
    border-left: 4px solid #f59e0b;
    color: #92400e;
  }

  .callout-title {
    font-weight: 700;
    margin-bottom: 4px;
    display: flex;
    align-items: center;
    gap: 6px;
  }

  /* Tables */
  table {
    width: 100%;
    border-collapse: collapse;
    margin: 14px 0 18px 0;
    font-size: 11pt;
    page-break-inside: avoid;
  }

  th, td {
    padding: 8px 12px;
    border: 1px solid #cbd5e1;
    text-align: left;
  }

  th {
    background: #f1f5f9;
    font-weight: 700;
    color: #0f172a;
  }

  tr:nth-child(even) {
    background: #f8fafc;
  }
</style>
</head>
<body>

<!-- COVER PAGE -->
<div class="cover-page">
  <div class="cover-header">
    <span class="cover-badge">🇳🇵 OFFICIAL MASTER REFERENCE & TUTORIAL MANUAL</span>
    <h1 class="cover-title">DOLPHIN LANGUAGE<br>FULL-STACK MASTERCLASS</h1>
    <div class="cover-subtitle">०-लेभल आधारभूत ज्ञानदेखि एड्भान्स इन्टरप्राइज फुलस्ट्याक, हार्डवेयर र NVR निर्माणसम्मको सम्पूर्ण गाइड</div>
  </div>

  <div class="cover-features">
    <div class="feature-box">
      <h4>⚡ Native C++17 Speed (5MB RAM)</h4>
      <p>Node.js र Python भन्दा ५० गुणा छिटो, कुनै node_modules बिना सिधै १ सानो बाइनरीमा चल्ने।</p>
    </div>
    <div class="feature-box">
      <h4>🌐 Complete Full-Stack Web + UB UI</h4>
      <p>HTTP REST APIs, WebSockets, र Universal Blocks (UB) बाट बिना React/Tailwind आधुनिक ड्यासबोर्ड।</p>
    </div>
    <div class="feature-box">
      <h4>📡 Titan Binary Protocol (0x5442)</h4>
      <p>अडियो, भिडियो, च्याट र सेन्सर डेटाका लागि २४-बाइटको अल्ट्रा-फास्ट रियल-टाइम प्रोटोकल।</p>
    </div>
    <div class="feature-box">
      <h4>🔌 Universal Hardware & MCU Flashing</h4>
      <p>Arduino Uno/Mega, ESP32, STM32, र TV Box मा सिधै फर्मवेयर तथा टेलिमेट्री नियन्त्रण।</p>
    </div>
    <div class="feature-box">
      <h4>🇳🇵 100-Year Bikram Sambat Engine</h4>
      <p>वि.सं. २००० देखि २१०० सम्मको आधिकारिक नेपाली पात्रो, मिति, बार, गते र समय सिधै इन-बिल्ट।</p>
    </div>
    <div class="feature-box">
      <h4>🛡️ Enterprise Security & 300-Ch NVR</h4>
      <p>DDoS डिफेन्स, फायरवाल, र ३०० क्यामेराको कमर्सियल स्मार्ट NVR एप्लायन्स सिस्टम।</p>
    </div>
  </div>

  <div class="cover-footer">
    <div><strong>लेखक/इन्जिनियर:</strong> शंकर फुयाल (Shankar Phuyal)</div>
    <div><strong>संस्करण:</strong> Dolphin v2.0 Enterprise Release</div>
    <div><strong>मिति:</strong> वि.सं. २०८३ भाद्र २ (2026 Edition)</div>
  </div>
</div>

<!-- TABLE OF CONTENTS -->
<div class="toc-page">
  <div class="toc-title">📖 विषय सूची (Table of Contents)</div>
  <ul class="toc-list">
    <li class="toc-item"><span class="toc-number">१.</span> परिचय, दर्शन र आधारभूत सिद्धान्त</li>
    <li class="toc-item"><span class="toc-number">२.</span> इन्स्टलेसन, सेटअप र टुलचेन कमाण्ड्स</li>
    <li class="toc-item"><span class="toc-number">३.</span> भेरिएबल्स, डेटा प्रकार र अपरेटरहरू</li>
    <li class="toc-item"><span class="toc-number">४.</span> कन्ट्रोल फ्लो, लुप्स र काउन्टर इन्जिन</li>
    <li class="toc-item"><span class="toc-number">५.</span> फंक्सन्स, लाम्ब्डा र एरो फंक्सनहरू</li>
    <li class="toc-item"><span class="toc-number">६.</span> डेटा स्ट्रक्चर्स: एरे र ५०+ आधुनिक मेथड्स</li>
    <li class="toc-item"><span class="toc-number">७.</span> अब्जेक्ट्स, नक्सा (Maps) र JSON पार्सिङ</li>
    <li class="toc-item"><span class="toc-number">८.</span> स्ट्रिङ र म्याथ लाइब्रेरी (Matrix Math & AI)</li>
    <li class="toc-item"><span class="toc-number">९.</span> फाइल सिस्टम र स्टोरेज (File I/O Engine)</li>
    <li class="toc-item"><span class="toc-number">१०.</span> असिन्क्रोनस प्रोग्रामिङ र इभेन्ट लुप</li>
    <li class="toc-item"><span class="toc-number">११.</span> एक्सेप्सन र एरर ह्यान्डलिङ (Try/Catch)</li>
    <li class="toc-item"><span class="toc-number">१२.</span> ०-लेभल वेब डेभलपमेन्ट: HTTP सर्भर र रूटिङ</li>
    <li class="toc-item"><span class="toc-number">१३.</span> REST APIs र ब्याकइन्ड माइक्रोसर्भिसेज</li>
    <li class="toc-item"><span class="toc-number">१४.</span> एम्बेडेड NoSQL डेटाबेस (Dolphin DB & CRUD)</li>
    <li class="toc-item"><span class="toc-number">१५.</span> Dolphin UB: आधुनिक फ्रन्टइन्ड UI इन्जिन</li>
    <li class="toc-item"><span class="toc-number">१६.</span> रियल-टाइम वेबसकेट्स (WebSockets RFC 6455)</li>
    <li class="toc-item"><span class="toc-number">१७.</span> टाइटन बाइनरी प्रोटोकल (Titan Protocol 0x5442)</li>
    <li class="toc-item"><span class="toc-number">१८.</span> १००-वर्षीय नेपाली विक्रम संवत् क्यालेन्डर</li>
    <li class="toc-item"><span class="toc-number">१९.</span> हार्डवेयर कर्नल र सिस्टम टेलिमेट्री (System.all)</li>
    <li class="toc-item"><span class="toc-number">२०.</span> माइक्रोकन्ट्रोलर र रोबोटिक्स (Arduino/ESP32)</li>
    <li class="toc-item"><span class="toc-number">२१.</span> कमर्सियल स्मार्ट NVR प्रोजेक्ट (300-CH Matrix)</li>
    <li class="toc-item"><span class="toc-number">२२.</span> कमर्सियल राउटर, साइबर सेक्युरिटी र फायरवाल</li>
    <li class="toc-item"><span class="toc-number">२३.</span> १००+ युनिभर्सल हार्डवेयर प्रडक्ट्स ब्लुप्रिन्ट</li>
    <li class="toc-item"><span class="toc-number">२४.</span> डिप्लोयमेन्ट, अप्टिमाइजेसन र उत्पादन निर्देशिका</li>
  </ul>
</div>

<!-- CHAPTER 1 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १ / CHAPTER 1</span>
    <h1 class="chapter-title">परिचय, दर्शन र आधारभूत सिद्धान्त (Introduction & Philosophy)</h1>
  </div>

  <h2>१.१ Dolphin Language के हो?</h2>
  <p>
    <strong>Dolphin Language</strong> एउटा आधुनिक, उच्च गतिको, र पूर्ण बहुउद्देश्यीय प्रोग्रामिङ भाषा (Universal Fullstack Language) हो। यो भाषा विशेष गरी <strong>Zero-Bloat</strong>, <strong>Ultra-Low Memory (5MB RAM)</strong>, र <strong>Native C++17 Machine Performance</strong> प्रदान गर्न तयार गरिएको हो।
  </p>
  <p>
    सामान्यतया आजको सफ्टवेयर बजारमा वेबका लागि <em>JavaScript/React/Node.js</em>, डेटाबेस र ब्याकइन्डका लागि <em>PHP/Python</em>, र हार्डवेयरका लागि <em>C/C++</em> सिक्नुपर्ने झन्झट छ। Dolphin ले यी सबै प्रविधिलाई <strong>एउटै सरल, सफा र शक्तिशाली सिन्ट्याक्स</strong> मा समेटेको छ।
  </p>

  <h2>१.२ किन Dolphin छान्ने? (The Core Advantages)</h2>
  <ul>
    <li><strong>⚡ Native Machine Speed:</strong> कुनै Java Virtual Machine (JVM) वा V8 JIT को वार्म-अप पर्खिनु पर्दैन; सिधै Native C++17 बाइनरीमा कम्पाइल हुन्छ।</li>
    <li><strong>🧠 ५ MB RAM मात्र खपत:</strong> जहाँ Node.js ले २०० MB खान्छ, त्यहाँ Dolphin ले जम्मा ५-१० MB मा ३०० वटा क्यामेराको NVR सर्भर चलाउन सक्छ।</li>
    <li><strong>📦 Zero `node_modules` झन्झट:</strong> ५०० MB को हजारौं डिपेन्डेन्सी डाउनलोड गर्नु पर्दैन; जम्मा एउटै ३ MB को पोर्टेबल <code>.exe</code> वा लिनक्स बाइनरी बन्छ।</li>
    <li><strong>🔌 ESP32 देखि सुपरकम्प्युटरसम्म:</strong> एउटै कोड ₹२०० को सानो ESP32 चिपमा पनि चल्छ र ठूला क्लाउड सर्भरमा पनि चल्छ।</li>
    <li><strong>🇳🇵 इन-बिल्ट नेपाली पात्रो:</strong> १००-वर्षीय विक्रम संवत् क्यालेन्डर (२०००-२१०० वि.सं.) सिधै भाषाको कोरमा उपलब्ध छ।</li>
  </ul>

  <div class="callout callout-info">
    <div class="callout-title">💡 मुख्य सिद्धान्त (Core Philosophy):</div>
    "Less is More, but Better" — जटिलता हटाउने, तर क्षमतामा कुनै सम्झौता नगर्ने। एउटै डेभलपरले पूरा हार्डवेयर र सफ्टवेयर एम्पायर एक्लै बनाउन सक्ने शक्ति दिनु नै Dolphin को मूल उद्देश्य हो।
  </div>
</div>

<!-- CHAPTER 2 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २ / CHAPTER 2</span>
    <h1 class="chapter-title">इन्स्टलेसन, सेटअप र कमाण्ड्स (Installation & CLI Guide)</h1>
  </div>

  <h2>२.१ सिस्टम स्वास्थ्य जाँच (Dolphin Doctor)</h2>
  <p>Dolphin इन्स्टल भएपछि तपाईंको कम्प्युटरमा कम्पाइलर, रनटाइम र वातावरण तयार छ कि छैन भनेर जाँच्न तलको कमाण्ड चलाउनुहोस्:</p>
  <pre><code><span class="keyword">dolphin</span> doctor</code></pre>
  <p>यसले निम्न अनुसार हरियो टिक भएको स्वास्थ्य रिपोर्ट देखाउँछ:</p>
  <pre><code>Dolphin Doctor — System Diagnostic Report
=================================================
  [C++ Compiler]      <span class="string">✓ Found (g++)</span>
  [Arduino CLI]       <span class="string">✓ Installed (Hardware Flashing Ready)</span>
  [DOLPHIN_RUNTIME]   <span class="string">✓ Configured (~/.dolphin/runtime_headers)</span>
  [Runtime Headers]   <span class="string">✓ Ready</span>
-------------------------------------------------
<span class="string">✓ Your Dolphin environment is healthy and ready to build!</span></code></pre>

  <h2>२.२ १-क्लिक VS Code Extension इन्स्टलेसन</h2>
  <p>VS Code मा Dolphin को सिन्ट्याक्स, अटो-कम्प्लिसन र स्निपेट्स सक्रिय गर्न सिधै टर्मिनलबाट हान्नुहोस्:</p>
  <pre><code><span class="keyword">dolphin</span> vscode</code></pre>

  <h2>२.३ मुख्य CLI कमाण्डहरूको सूची</h2>
  <table>
    <tr><th>कमाण्ड (Command)</th><th>विवरण (Description)</th></tr>
    <tr><td><code>dolphin new my_app</code></td><td>नयाँ Dolphin प्रोजेक्ट सिर्जना गर्ने</td></tr>
    <tr><td><code>dolphin run main.dolphin</code></td><td>Dolphin फाइल सिधै चलाउने (Just-In-Time)</td></tr>
    <tr><td><code>dolphin build app.dolphin</code></td><td>स्ट्यान्डअलोन नेटिभ <code>.exe</code> बाइनरी बनाउने</td></tr>
    <tr><td><code>dolphin toolchain install all</code></td><td>सबै माइक्रोकन्ट्रोलर फ्ल्यासिङ टुलहरू इन्स्टल गर्ने</td></tr>
    <tr><td><code>dolphin stop</code></td><td>पृष्ठभूमिमा चलेका सबै सर्भर प्रक्रियाहरू रोक्ने</td></tr>
  </table>
</div>

<!-- CHAPTER 3 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ३ / CHAPTER 3</span>
    <h1 class="chapter-title">भेरिएबल्स, डेटा प्रकार र अपरेटरहरू (Variables, Types & Operators)</h1>
  </div>

  <h2>३.१ भेरिएबल घोषणा (Variables & Constants)</h2>
  <p>Dolphin मा भेरिएबल घोषणा गर्न <code>var</code> र स्थिर मानका लागि <code>const</code> प्रयोग गरिन्छ:</p>
  <pre><code><span class="comment"># भेरिएबल घोषणा (Dynamic Typing)</span>
<span class="keyword">var</span> name = <span class="string">"Dolphin Language"</span>
<span class="keyword">var</span> version = <span class="number">2.0</span>
<span class="keyword">var</span> isActive = <span class="keyword">true</span>
<span class="keyword">var</span> cameraCount = <span class="number">300</span>

<span class="comment"># स्थिर मान (Immutable Constant)</span>
<span class="keyword">const</span> TITAN_PORT = <span class="number">8888</span>
<span class="keyword">const</span> WEB_PORT = <span class="number">8080</span>

<span class="function">println</span>(<span class="string">"सफ्टवेयर: "</span> + name + <span class="string">" v"</span> + version)
<span class="function">println</span>(<span class="string">"सक्रिय क्यामेरा: "</span> + cameraCount)</code></pre>

  <h2>३.२ अपरेटरहरू (Operators)</h2>
  <p>Dolphin ले गणितीय, तुलनात्मक, र तार्किक अपरेटरहरूलाई पूर्ण समर्थन गर्दछ:</p>
  <pre><code><span class="keyword">var</span> a = <span class="number">25</span>
<span class="keyword">var</span> b = <span class="number">10</span>

<span class="function">println</span>(a + b)  <span class="comment"># जोड: 35</span>
<span class="function">println</span>(a - b)  <span class="comment"># घटाउ: 15</span>
<span class="function">println</span>(a * b)  <span class="comment"># गुणन: 250</span>
<span class="function">println</span>(a / b)  <span class="comment"># भाग: 2.5</span>
<span class="function">println</span>(a % b)  <span class="comment"># शेष: 5</span>

<span class="comment"># तार्किक अपरेटर (and, or, not)</span>
<span class="keyword">if</span> (a > <span class="number">20</span> <span class="keyword">and</span> b < <span class="number">15</span>) {
    <span class="function">println</span>(<span class="string">"दिएका दुवै सर्तहरू सत्य छन्!"</span>)
}</code></pre>
</div>

<!-- CHAPTER 4 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ४ / CHAPTER 4</span>
    <h1 class="chapter-title">कन्ट्रोल फ्लो, लुप्स र काउन्टर इन्जिन (Control Flow & Loops)</h1>
  </div>

  <h2>४.१ सर्तहरू (If-Else Conditions)</h2>
  <pre><code><span class="keyword">var</span> load = <span class="class">System</span>.<span class="function">cpu</span>().percent

<span class="keyword">if</span> (load > <span class="number">85.0</span>) {
    <span class="function">println</span>(<span class="string">"🚨 चेतावनी: CPU लोड अति उच्च भयो ("</span> + load + <span class="string">"%)!"</span>)
} <span class="keyword">else if</span> (load > <span class="number">50.0</span>) {
    <span class="function">println</span>(<span class="string">"⚡ मध्यम लोड ("</span> + load + <span class="string">"%)"</span>)
} <span class="keyword">else</span> {
    <span class="function">println</span>(<span class="string">"✅ सामान्य लोड ("</span> + load + <span class="string">"%)"</span>)
}</code></pre>

  <h2>४.२ शक्तिशाली लुपिङ संरचनाहरू (Loops in Dolphin)</h2>
  <p>Dolphin मा ४ प्रकारका लुपहरू उपलब्ध छन्:</p>
  <pre><code><span class="comment"># १. Range Loop (शून्यदेखि ५ सम्म)</span>
<span class="keyword">loop</span> (i, <span class="number">0</span>, <span class="number">5</span>) {
    <span class="function">println</span>(<span class="string">"गन्ती: "</span> + i)
}

<span class="comment"># २. Foreach Loop (एरेका सबै तत्वहरू घुमाउने)</span>
<span class="keyword">var</span> devices = [<span class="string">"NVR"</span>, <span class="string">"PBX"</span>, <span class="string">"Router"</span>, <span class="string">"SmartWatch"</span>]
<span class="keyword">loop</span> (item <span class="keyword">in</span> devices) {
    <span class="function">println</span>(<span class="string">"डिभाइस: "</span> + item)
}

<span class="comment"># ३. While Loop (सर्त रहुन्जेल चल्ने)</span>
<span class="keyword">var</span> count = <span class="number">3</span>
<span class="keyword">loop</span> (count > <span class="number">0</span>) {
    <span class="function">println</span>(<span class="string">"काउन्टडाउन: "</span> + count)
    count = count - <span class="number">1</span>
}

<span class="comment"># ४. २-आयामी ग्रिड काउन्टर (2D Matrix Iteration)</span>
<span class="function">count</span>([<span class="number">3</span>, <span class="number">3</span>], (r, c) => {
    <span class="function">println</span>(<span class="string">"ग्रिड सेल: ["</span> + r + <span class="string">", "</span> + c + <span class="string">"]"</span>)
})</code></pre>
</div>

<!-- CHAPTER 5 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ५ / CHAPTER 5</span>
    <h1 class="chapter-title">फंक्सन्स, लाम्ब्डा र एरो फंक्सनहरू (Functions & Arrow Lambdas)</h1>
  </div>

  <h2>५.१ सामान्य फंक्सन (Named Functions)</h2>
  <pre><code><span class="keyword">fn</span> <span class="function">calculateStorageRequired</span>(cameraCount, days) {
    <span class="comment"># प्रति क्यामेरा प्रतिदिन २० GB हिसाब गर्दा</span>
    <span class="keyword">var</span> totalGB = cameraCount * days * <span class="number">20</span>
    <span class="keyword">var</span> totalTB = totalGB / <span class="number">1024</span>
    <span class="keyword">return</span> totalTB
}

<span class="keyword">var</span> storageNeeded = <span class="function">calculateStorageRequired</span>(<span class="number">300</span>, <span class="number">30</span>)
<span class="function">println</span>(<span class="string">"३०० क्यामेराको ३० दिनका लागि चाहिने भण्डारण: "</span> + storageNeeded + <span class="string">" TB"</span>)</code></pre>

  <h2>५.२ आधुनिक एरो फंक्सनहरू (Arrow Functions <code>=></code>)</h2>
  <p>Dolphin मा JavaScript जस्तै सबै प्रकारका एरो फंक्सनहरू १००% चल्छन्:</p>
  <pre><code><span class="comment"># १. एकल प्यारामीटर एरो</span>
<span class="keyword">var</span> square = x => x * x
<span class="function">println</span>(square(<span class="number">8</span>)) <span class="comment"># ६४</span>

<span class="comment"># २. बहु-प्यारामीटर एरो</span>
<span class="keyword">var</span> multiply = (a, b) => a * b
<span class="function">println</span>(multiply(<span class="number">6</span>, <span class="number">7</span>)) <span class="comment"># ४२</span>

<span class="comment"># ३. ब्लक बडी भएको एरो फंक्सन</span>
<span class="keyword">var</span> generateAlert = (type, msg) => {
    <span class="keyword">var</span> timestamp = <span class="function">aja</span>().samaya
    <span class="keyword">return</span> <span class="string">"["</span> + timestamp + <span class="string">"] "</span> + type + <span class="string">": "</span> + msg
}
<span class="function">println</span>(generateAlert(<span class="string">"FIRE_ALARM"</span>, <span class="string">"पहिलो तलामा आगोको संकेत!"</span>))</code></pre>
</div>

<!-- CHAPTER 6 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ६ / CHAPTER 6</span>
    <h1 class="chapter-title">डेटा स्ट्रक्चर्स: एरे र ५०+ आधुनिक मेथड्स (Arrays & Methods)</h1>
  </div>

  <h2>६.१ एरे बनाउने र हेरफेर गर्ने</h2>
  <pre><code><span class="keyword">var</span> cameras = [<span class="string">"Main Gate"</span>, <span class="string">"Reception"</span>, <span class="string">"Parking"</span>, <span class="string">"Server Room"</span>]

cameras.<span class="function">push</span>(<span class="string">"Roof Top"</span>)     <span class="comment"># पछाडि थप्ने</span>
cameras.<span class="function">pop</span>()                 <span class="comment"># पछाडिको हटाउने</span>
<span class="function">println</span>(<span class="string">"कुल क्यामेराहरू: "</span> + <span class="function">len</span>(cameras))
<span class="function">println</span>(<span class="string">"Parking छ कि छैन? "</span> + cameras.<span class="function">includes</span>(<span class="string">"Parking"</span>))</code></pre>

  <h2>६.२ कार्यात्मक एरे अपरेसनहरू (Functional Programming)</h2>
  <pre><code><span class="keyword">var</span> temperatures = [<span class="number">28.5</span>, <span class="number">32.1</span>, <span class="number">45.0</span>, <span class="number">22.4</span>, <span class="number">55.2</span>]

<span class="comment"># ४० डिग्रीभन्दा माथिका खतरनाक तापक्रम मात्र छान्ने (Filter)</span>
<span class="keyword">var</span> dangerousTemps = temperatures.<span class="function">filter</span>(t => t > <span class="number">40.0</span>)
<span class="function">println</span>(<span class="string">"उच्च तापक्रम: "</span> + dangerousTemps)

<span class="comment"># सबै तापक्रमलाई फरेनहाइटमा रूपान्तरण गर्ने (Map)</span>
<span class="keyword">var</span> inFahrenheit = temperatures.<span class="function">map</span>(c => (c * <span class="number">9</span>/<span class="number">5</span>) + <span class="number">32</span>)
<span class="function">println</span>(<span class="string">"फरेनहाइटमा: "</span> + inFahrenheit)

<span class="comment"># औसत तापक्रम निकाल्ने (Reduce)</span>
<span class="keyword">var</span> sum = temperatures.<span class="function">reduce</span>((acc, val) => acc + val, <span class="number">0</span>)
<span class="function">println</span>(<span class="string">"औसत तापक्रम: "</span> + (sum / <span class="function">len</span>(temperatures)))</code></pre>
</div>

<!-- CHAPTER 7 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ७ / CHAPTER 7</span>
    <h1 class="chapter-title">अब्जेक्ट्स, नक्सा (Maps) र JSON पार्सिङ (Objects & JSON)</h1>
  </div>

  <h2>७.१ अब्जेक्ट सिर्जना र एक्सेस</h2>
  <pre><code><span class="keyword">var</span> nvrConfig = {
    name: <span class="string">"Dolphin Super NVR Pro"</span>,
    version: <span class="string">"2.0.0"</span>,
    port: <span class="number">8080</span>,
    titan_port: <span class="number">8888</span>,
    storage: {
        path: <span class="string">"D:/recordings"</span>,
        max_tb: <span class="number">10</span>,
        loop_recording: <span class="keyword">true</span>
    },
    features: [<span class="string">"Motion Detection"</span>, <span class="string">"Face Recognition"</span>, <span class="string">"Titan Alarm"</span>]
}

<span class="function">println</span>(<span class="string">"NVR नाम: "</span> + nvrConfig.name)
<span class="function">println</span>(<span class="string">"रेकर्डिङ बाटो: "</span> + nvrConfig.storage.path)</code></pre>

  <h2>७.२ JSON Serialization & Parsing</h2>
  <pre><code><span class="comment"># अब्जेक्टलाई JSON स्ट्रिङमा बदल्ने (Stringify)</span>
<span class="keyword">var</span> jsonString = <span class="class">JSON</span>.<span class="function">stringify</span>(nvrConfig)
<span class="function">println</span>(<span class="string">"JSON Payload: "</span> + jsonString)

<span class="comment"># JSON स्ट्रिङलाई फेरि अब्जेक्टमा बदल्ने (Parse)</span>
<span class="keyword">var</span> parsedObject = <span class="class">JSON</span>.<span class="function">parse</span>(jsonString)
<span class="function">println</span>(<span class="string">"पार्स गरिएको नाम: "</span> + parsedObject.name)</code></pre>
</div>

<!-- CHAPTER 8 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ८ / CHAPTER 8</span>
    <h1 class="chapter-title">स्ट्रिङ, म्याथ र AI म्याट्रिक्स लाइब्रेरी (Strings, Math & AI)</h1>
  </div>

  <h2>८.१ स्ट्रिङ विधिहरू (String Methods)</h2>
  <pre><code><span class="keyword">var</span> msg = <span class="string">"  Dolphin Language Fullstack v2.0  "</span>

<span class="function">println</span>(msg.<span class="function">trim</span>())                      <span class="comment"># दायाँबायाँको स्पेस हटाउने</span>
<span class="function">println</span>(msg.<span class="function">toUpperCase</span>())              <span class="comment"># ठूलो अक्षर</span>
<span class="function">println</span>(msg.<span class="function">toLowerCase</span>())              <span class="comment"># सानो अक्षर</span>
<span class="function">println</span>(msg.<span class="function">contains</span>(<span class="string">"Fullstack"</span>))       <span class="comment"># शब्द छ कि छैन जाँच</span>
<span class="function">println</span>(msg.<span class="function">replace</span>(<span class="string">"v2.0"</span>, <span class="string">"v3.0"</span>))     <span class="comment"># शब्द बदल्ने</span></code></pre>

  <h2>८.२ AI र मेशिन लर्निङका लागि म्याट्रिक्स गणित (Matrix Math)</h2>
  <p>Dolphin ले न्यूरल नेटवर्क र मेशिन लर्निङका लागि नेटिभ म्याट्रिक्स इन्जिन प्रदान गर्छ:</p>
  <pre><code><span class="comment"># २x२ म्याट्रिक्स सिर्जना गर्ने</span>
<span class="keyword">var</span> m1 = <span class="class">Matrix</span>.<span class="function">create</span>(<span class="number">2</span>, <span class="number">2</span>, [<span class="number">1.0</span>, <span class="number">2.0</span>, <span class="number">3.0</span>, <span class="number">4.0</span>])
<span class="keyword">var</span> m2 = <span class="class">Matrix</span>.<span class="function">create</span>(<span class="number">2</span>, <span class="number">2</span>, [<span class="number">2.0</span>, <span class="number">0.0</span>, <span class="number">1.0</span>, <span class="number">2.0</span>])

<span class="comment"># म्याट्रिक्स गुणन (Matrix Multiplication)</span>
<span class="keyword">var</span> product = m1.<span class="function">matmul</span>(m2)
<span class="function">println</span>(<span class="string">"म्याट्रिक्स गुणनफल: "</span> + product.<span class="function">toArray</span>())

<span class="comment"># Sigmoid Activation Function</span>
<span class="keyword">var</span> activated = product.<span class="function">sigmoid</span>()
<span class="function">println</span>(<span class="string">"Sigmoid Output: "</span> + activated.<span class="function">toArray</span>())</code></pre>
</div>

<!-- CHAPTER 9 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ९ / CHAPTER 9</span>
    <h1 class="chapter-title">फाइल सिस्टम र स्टोरेज (File System & I/O Engine)</h1>
  </div>

  <h2>९.१ फाइल पढ्ने, लेख्ने र थप्ने</h2>
  <pre><code><span class="comment"># १. फाइल लेख्ने (Write)</span>
<span class="class">File</span>.<span class="function">write</span>(<span class="string">"system_config.json"</span>, <span class="class">JSON</span>.<span class="function">stringify</span>({ ip: <span class="string">"192.168.1.10"</span>, mode: <span class="string">"NVR_SERVER"</span> }))

<span class="comment"># २. फाइल छ कि छैन जाँच्ने (Exists)</span>
<span class="keyword">if</span> (<span class="class">File</span>.<span class="function">exists</span>(<span class="string">"system_config.json"</span>)) {
    <span class="comment"># ३. फाइलको डाटा पढ्ने (Read)</span>
    <span class="keyword">var</span> content = <span class="class">File</span>.<span class="function">read</span>(<span class="string">"system_config.json"</span>)
    <span class="function">println</span>(<span class="string">"फाइल डाटा: "</span> + content)
}

<span class="comment"># ४. लग फाइलमा लाइन थप्ने (Append)</span>
<span class="class">File</span>.<span class="function">append</span>(<span class="string">"security.log"</span>, <span class="string">"["</span> + <span class="function">aja</span>().timestamp + <span class="string">"] User Admin logged in\n"</span>)</code></pre>
</div>

<!-- CHAPTER 10 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १० / CHAPTER 10</span>
    <h1 class="chapter-title">असिन्क्रोनस प्रोग्रामिङ र इभेन्ट लुप (Async, Await & EventLoop)</h1>
  </div>

  <h2>१०.१ Async र Await को प्रयोग</h2>
  <pre><code><span class="keyword">fn</span> <span class="function">fetchCameraSnapshot</span>(camId) {
    <span class="keyword">return</span> <span class="keyword">new</span> <span class="class">Promise</span>(resolve => {
        <span class="function">setTimeout</span>(() => {
            resolve(<span class="string">"📷 Snapshot Ready from Cam-"</span> + camId)
        }, <span class="number">1000</span>)
    })
}

<span class="keyword">async fn</span> <span class="function">processAllCameras</span>() {
    <span class="function">println</span>(<span class="string">"क्यामेरा स्न्यापसट लोड हुँदैछ..."</span>)
    <span class="keyword">var</span> result = <span class="keyword">await</span> <span class="function">fetchCameraSnapshot</span>(<span class="number">101</span>)
    <span class="function">println</span>(<span class="string">"प्राप्त भयो: "</span> + result)
}

<span class="function">processAllCameras</span>()</code></pre>

  <h2>१०.२ टाइमर र इभेन्ट इमिटर (Timers & Events)</h2>
  <pre><code><span class="comment"># हरेक ५ सेकेन्डमा सर्भर स्वास्थ्य चेक गर्ने</span>
<span class="function">setInterval</span>(() => {
    <span class="keyword">var</span> mem = <span class="class">System</span>.<span class="function">ram</span>()
    <span class="function">println</span>(<span class="string">"🧠 Live RAM: "</span> + mem.formatted)
}, <span class="number">5000</span>)</code></pre>
</div>

<!-- CHAPTER 11 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय ११ / CHAPTER 11</span>
    <h1 class="chapter-title">एक्सेप्सन र एरर ह्यान्डलिङ (Try/Catch Error Handling)</h1>
  </div>

  <h2>११.१ त्रुटि व्यवस्थापन (Exception Handling)</h2>
  <pre><code><span class="keyword">fn</span> <span class="function">connectToCamera</span>(ipAddress) {
    <span class="keyword">if</span> (ipAddress == <span class="string">""</span>) {
        <span class="keyword">throw</span> <span class="string">"क्यामेराको IP Address खाली हुन सक्दैन!"</span>
    }
    <span class="keyword">return</span> <span class="string">"क्यामेरा "</span> + ipAddress + <span class="string">" मा सफलतापूर्वक जोडियो।"</span>
}

<span class="keyword">try</span> {
    <span class="keyword">var</span> status = <span class="function">connectToCamera</span>(<span class="string">""</span>)
    <span class="function">println</span>(status)
} <span class="keyword">catch</span> (err) {
    <span class="function">println</span>(<span class="string">"❌ समातिएको त्रुटि (Error Caught): "</span> + err)
} <span class="keyword">finally</span> {
    <span class="function">println</span>(<span class="string">"सधैं चल्ने क्लिनअप कोड।"</span>)
}</code></pre>
</div>

<!-- CHAPTER 12 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १२ / CHAPTER 12</span>
    <h1 class="chapter-title">०-लेभल वेब डेभलपमेन्ट: HTTP सर्भर र रूटिङ (Web Server & Routing)</h1>
  </div>

  <h2>१२.१ पहिलो HTTP वेब सर्भर (Hello World Web Server)</h2>
  <p>Dolphin मा कुनै बाहिरी लाइब्रेरी वा Apache/Nginx बिना सिधै सर्भर सुरु हुन्छ:</p>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/web"</span>

<span class="keyword">var</span> server = <span class="class">HTTP</span>.<span class="function">Server</span>()

<span class="comment"># होमपेज रूट (Home Route)</span>
server.<span class="function">get</span>(<span class="string">"/"</span>, (req, res) => {
    res.<span class="function">html</span>(<span class="string">"&lt;h1 style='color: #0284c7;'&gt;🐬 नमस्ते Dolphin Web Server!&lt;/h1&gt;&lt;p&gt;यो C++17 नेटिभ स्पिडमा चलिरहेको छ।&lt;/p&gt;"</span>)
})

<span class="comment"># पोर्ट ८०८० मा सुन्ने</span>
server.<span class="function">listen</span>(<span class="number">8080</span>)
<span class="function">println</span>(<span class="string">"🚀 सर्भर तयार भयो: http://localhost:8080"</span>)</code></pre>

  <h2>१२.२ URL Parameters & Query Strings</h2>
  <pre><code><span class="comment"># डाइनामिक क्यामेरा भिडियो रूट</span>
server.<span class="function">get</span>(<span class="string">"/camera/:id"</span>, (req, res) => {
    <span class="keyword">var</span> camId = req.params.id
    res.<span class="function">json</span>({
        camera_id: camId,
        stream_url: <span class="string">"rtsp://192.168.1.100:554/ch"</span> + camId,
        status: <span class="string">"STREAMING_ONLINE"</span>
    })
})</code></pre>
</div>

<!-- CHAPTER 13 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १३ / CHAPTER 13</span>
    <h1 class="chapter-title">REST APIs र ब्याकइन्ड माइक्रोसर्भिसेज (REST APIs & JSON Backend)</h1>
  </div>

  <h2>१३.१ इन्टरप्राइज REST API निर्माण (CRUD Endpoints)</h2>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/web"</span>

<span class="keyword">var</span> app = <span class="class">HTTP</span>.<span class="function">Server</span>()

<span class="keyword">var</span> cameraDatabase = [
    { id: <span class="number">1</span>, name: <span class="string">"Main Gate 4K"</span>, ip: <span class="string">"192.168.1.50"</span>, status: <span class="string">"ACTIVE"</span> },
    { id: <span class="number">2</span>, name: <span class="string">"Lobby PTZ"</span>, ip: <span class="string">"192.168.1.51"</span>, status: <span class="string">"ACTIVE"</span> }
]

<span class="comment"># १. GET: सबै क्यामेराको सूची तान्ने</span>
app.<span class="function">get</span>(<span class="string">"/api/cameras"</span>, (req, res) => {
    res.<span class="function">json</span>({ total: <span class="function">len</span>(cameraDatabase), data: cameraDatabase })
})

<span class="comment"># २. POST: नयाँ क्यामेरा दर्ता गर्ने</span>
app.<span class="function">post</span>(<span class="string">"/api/cameras"</span>, (req, res) => {
    <span class="keyword">var</span> newCam = req.body
    newCam.id = <span class="function">len</span>(cameraDatabase) + <span class="number">1</span>
    cameraDatabase.<span class="function">push</span>(newCam)
    res.<span class="function">status</span>(<span class="number">201</span>).<span class="function">json</span>({ message: <span class="string">"नयाँ क्यामेरा दर्ता भयो"</span>, camera: newCam })
})

app.<span class="function">listen</span>(<span class="number">8080</span>)</code></pre>
</div>

<!-- CHAPTER 14 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १४ / CHAPTER 14</span>
    <h1 class="chapter-title">एम्बेडेड NoSQL डेटाबेस (Dolphin DB & Document CRUD)</h1>
  </div>

  <h2>१४.१ इन-बिल्ट डकुमेन्ट डेटाबेस इन्जिन (Embedded DB)</h2>
  <p>Dolphin मा कुनै अलग MySQL वा MongoDB सर्भर इन्स्टल नगरी सिधै १ लाइनमा नोएसक्युएल डेटाबेस खुल्छ:</p>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/db"</span>

<span class="comment"># १. डेटाबेस फाइल खोल्ने (Auto-created if not exists)</span>
<span class="keyword">var</span> db = <span class="class">DB</span>.<span class="function">open</span>(<span class="string">"nvr_appliance.db"</span>)
<span class="keyword">var</span> alerts = db.<span class="function">collection</span>(<span class="string">"alerts"</span>)

<span class="comment"># २. नयाँ रेकर्ड इन्सर्ट गर्ने (Insert)</span>
alerts.<span class="function">insert</span>({
    event: <span class="string">"MOTION_DETECTED"</span>,
    camera: <span class="string">"Cam-05 (Server Room)"</span>,
    miti: <span class="function">aja</span>().miti,
    timestamp: <span class="function">aja</span>().timestamp
})

<span class="comment"># ३. डेटा खोज्ने र फिल्टर गर्ने (Find)</span>
<span class="keyword">var</span> allMotionAlerts = alerts.<span class="function">find</span>({ event: <span class="string">"MOTION_DETECTED"</span> })
<span class="function">println</span>(<span class="string">"भेटिएका मोसन अलर्टहरू: "</span> + <span class="class">JSON</span>.<span class="function">stringify</span>(allMotionAlerts))</code></pre>
</div>

<!-- CHAPTER 15 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १५ / CHAPTER 15</span>
    <h1 class="chapter-title">Dolphin UB: आधुनिक फ्रन्टइन्ड UI इन्जिन (Universal Blocks UI)</h1>
  </div>

  <h2>१५.१ Zero-NPM / Zero-Tailwind Modern UI</h2>
  <p>
    <strong>Dolphin UB (Universal Blocks)</strong> ले React, Vue, वा TailwindCSS को कुनै झन्झट बिना सिधै सर्भरबाटै आधुनिक, एनिमेटेड र रेस्पोन्सिभ ड्यासबोर्डहरू उत्पन्न गर्दछ:
  </p>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/web"</span>
<span class="keyword">import</span> <span class="string">"@dolphin/ub"</span>

<span class="keyword">var</span> app = <span class="class">HTTP</span>.<span class="function">Server</span>()

app.<span class="function">get</span>(<span class="string">"/dashboard"</span>, (req, res) => {
    <span class="comment"># १. नयाँ UB पेज सिर्जना गर्ने</span>
    <span class="keyword">var</span> page = <span class="class">UB</span>.<span class="function">page</span>({ title: <span class="string">"Enterprise NVR Monitor"</span>, theme: <span class="string">"dark"</span> })

    <span class="comment"># २. हेडर र ब्रान्डिङ ब्याड्ज</span>
    page.<span class="function">add</span>(<span class="class">UB</span>.<span class="function">header</span>({
        title: <span class="string">"🐬 Dolphin Enterprise NVR Pro"</span>,
        subtitle: <span class="string">"३००-च्यानल म्याट्रिक्स लाइभ टेलिमेट्री र नियन्त्रण कक्ष"</span>,
        badge: <span class="string">"LIVE 0x5442"</span>
    }))

    <span class="comment"># ३. ४-कोलम स्टाटिस्टिक्स कार्ड ग्रिड</span>
    page.<span class="function">add</span>(<span class="class">UB</span>.<span class="function">grid</span>([
        <span class="class">UB</span>.<span class="function">stat</span>({ label: <span class="string">"RAM प्रयोग"</span>, value: <span class="class">System</span>.<span class="function">ram</span>().formatted, icon: <span class="string">"🧠"</span>, color: <span class="string">"blue"</span> }),
        <span class="class">UB</span>.<span class="function">stat</span>({ label: <span class="string">"हार्डडिस्क"</span>, value: <span class="class">System</span>.<span class="function">storage</span>().formatted, icon: <span class="string">"💾"</span>, color: <span class="string">"purple"</span> }),
        <span class="class">UB</span>.<span class="function">stat</span>({ label: <span class="string">"CPU लोड"</span>, value: <span class="class">System</span>.<span class="function">cpu</span>().formatted, icon: <span class="string">"⚡"</span>, color: <span class="string">"amber"</span> }),
        <span class="class">UB</span>.<span class="function">stat</span>({ label: <span class="string">"नेपाली मिति"</span>, value: <span class="function">aja</span>().miti, icon: <span class="string">"🇳🇵"</span>, color: <span class="string">"emerald"</span> })
    ]))

    res.<span class="function">html</span>(page.<span class="function">render</span>())
})

app.<span class="function">listen</span>(<span class="number">8080</span>)</code></pre>
</div>

<!-- CHAPTER 16 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १६ / CHAPTER 16</span>
    <h1 class="chapter-title">रियल-टाइम वेबसकेट्स (WebSockets RFC 6455)</h1>
  </div>

  <h2>१६.१ Real-Time WebSocket Server & Client Broadcast</h2>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/ws"</span>

<span class="keyword">var</span> wsServer = <span class="class">WebSocket</span>.<span class="function">Server</span>(<span class="number">8081</span>)

wsServer.<span class="function">on</span>(<span class="string">"connection"</span>, socket => {
    <span class="function">println</span>(<span class="string">"⚡ नयाँ क्लाइन्ट WebSocket मा जोडियो!"</span>)

    socket.<span class="function">on</span>(<span class="string">"message"</span>, msg => {
        <span class="function">println</span>(<span class="string">"आएको सन्देश: "</span> + msg)
        <span class="comment"># सबै जोडिएका प्रयोगकर्तालाई तत्कालै ब्रोडकास्ट गर्ने</span>
        wsServer.<span class="function">broadcast</span>(<span class="string">"Echo: "</span> + msg)
    })
})</code></pre>
</div>

<!-- CHAPTER 17 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १७ / CHAPTER 17</span>
    <h1 class="chapter-title">टाइटन बाइनरी प्रोटोकल (Titan Protocol 0x5442)</h1>
  </div>

  <h2>१७.१ Titan २४-बाइट बाइनरी फ्रेमको संरचना</h2>
  <p>
    <strong>Titan Protocol</strong> अडियो, भिडियो, च्याट र सेन्सर डेटालाई ०-विलम्ब (Zero Latency) मा पठाउन डिजाइन गरिएको हो। यसको फ्रेम २४ बाइटको निश्चित हेडरमा आधारित हुन्छ:
  </p>
  <table>
    <tr><th>अन्तर (Offset)</th><th>आकार (Size)</th><th>नाम (Field)</th><th>विवरण (Description)</th></tr>
    <tr><td>0 - 1</td><td>2 Bytes</td><td>Magic</td><td><code>0x5442</code> ("TB" - Titan Binary)</td></tr>
    <tr><td>2</td><td>1 Byte</td><td>Version</td><td><code>0x02</code> (Titan Protocol v2.0)</td></tr>
    <tr><td>3</td><td>1 Byte</td><td>Command</td><td><code>0x47</code> (Notification), <code>0x49</code> (Alarm)</td></tr>
    <tr><td>4 - 7</td><td>4 Bytes</td><td>Seq / Flags</td><td>ट्रान्सपोर्ट फ्ल्याग (WiFi, BLE, LoRa, LAN)</td></tr>
    <tr><td>8 - 11</td><td>4 Bytes</td><td>Sender ID</td><td>डिभाइस ID (NVR, क्यामेरा, सेन्सर)</td></tr>
    <tr><td>12 - 15</td><td>4 Bytes</td><td>Target ID</td><td>गन्तव्य ID (0 = ब्रोडकास्ट)</td></tr>
    <tr><td>16 - 19</td><td>4 Bytes</td><td>Payload Length</td><td>पेलोडको वास्तविक बाइट लम्बाइ</td></tr>
    <tr><td>20 - 23</td><td>4 Bytes</td><td>CRC / Reserved</td><td>डेटा सुरक्षा र चेकसम</td></tr>
  </table>

  <h2>१७.२ मोबाइलमा टाइटन सेक्युरिटी अलार्म पठाउने कोड</h2>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/titan"</span>

<span class="keyword">var</span> alertPacket = <span class="class">Titan</span>.<span class="function">pack</span>(<span class="number">0x47</span>, <span class="number">100</span>, <span class="number">0</span>, <span class="class">JSON</span>.<span class="function">stringify</span>({
    type: <span class="string">"INTRUSION_ALERT"</span>,
    camera: <span class="string">"Zone-A Perimeter"</span>,
    miti: <span class="function">aja</span>().miti
}))

<span class="comment"># WiFi र BLE मार्फत तुरुन्तै मोबाइलमा साइरन बजाउने</span>
<span class="class">Titan</span>.<span class="function">broadcast</span>(alertPacket)</code></pre>
</div>

<!-- CHAPTER 18 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १८ / CHAPTER 18</span>
    <h1 class="chapter-title">१००-वर्षीय नेपाली विक्रम संवत् क्यालेन्डर (100-Year Nepali Patro Engine)</h1>
  </div>

  <h2>१८.१ वि.सं. २००० देखि २१०० सम्मको आधिकारिक इन्जिन</h2>
  <p>Dolphin मा कुनै बाहिरी npm लाइब्रेरी बिना सिधै शुद्ध विक्रम संवत् मिति, गते, बार, र समय प्राप्त हुन्छ:</p>
  <pre><code><span class="comment"># आजको नेपाली मिति वस्तु</span>
<span class="keyword">var</span> today = <span class="function">aja</span>()

<span class="function">println</span>(<span class="string">"नेपाली मिति: "</span> + today.miti)   <span class="comment"># २०८३ भाद्र २, मंगलबार</span>
<span class="function">println</span>(<span class="string">"गते:        "</span> + today.gate)   <span class="comment"># २</span>
<span class="function">println</span>(<span class="string">"बार:        "</span> + today.bar)    <span class="comment"># मंगलबार</span>
<span class="function">println</span>(<span class="string">"समय:        "</span> + today.samaya) <span class="comment"># ०२:५२ PM</span>
<span class="function">println</span>(<span class="string">"मानक रूप:   "</span> + today.bs)     <span class="comment"># 2083-05-02</span></code></pre>
</div>

<!-- CHAPTER 19 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय १९ / CHAPTER 19</span>
    <h1 class="chapter-title">हार्डवेयर कर्नल र सिस्टम टेलिमेट्री (Live System Diagnostics)</h1>
  </div>

  <h2>१९.१ वास्तविक कम्प्युटर/सर्भर स्वास्थ्य निगरानी</h2>
  <pre><code><span class="comment"># १. र्याम (RAM)</span>
<span class="keyword">var</span> ram = <span class="class">System</span>.<span class="function">ram</span>()
<span class="function">println</span>(<span class="string">"🧠 RAM: "</span> + ram.formatted) <span class="comment"># 7 MB / 15.4 GB (44%)</span>

<span class="comment"># २. भण्डारण (Hard Disk / SSD)</span>
<span class="keyword">var</span> disk = <span class="class">System</span>.<span class="function">storage</span>()
<span class="function">println</span>(<span class="string">"💾 SSD: "</span> + disk.formatted) <span class="comment"># 246 GB Free / 276 GB (10% Used)</span>

<span class="comment"># ३. सिलिकन चिप र माइक्रोकन्ट्रोलर मोडेल</span>
<span class="keyword">var</span> chip = <span class="class">Board</span>.<span class="function">chip</span>()
<span class="function">println</span>(<span class="string">"🔬 Chip: "</span> + chip.formatted) <span class="comment"># x86_64 Multi-Core Host CPU (12 Logical Cores)</span>

<span class="comment"># ४. सबै मेट्रिक्स एकैचोटि स्न्यापसट</span>
<span class="keyword">var</span> allMetrics = <span class="class">System</span>.<span class="function">all</span>()
<span class="function">println</span>(<span class="class">JSON</span>.<span class="function">stringify</span>(allMetrics))</code></pre>
</div>

<!-- CHAPTER 20 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २० / CHAPTER 20</span>
    <h1 class="chapter-title">माइक्रोकन्ट्रोलर र रोबोटिक्स (Arduino & ESP32 Flashing)</h1>
  </div>

  <h2>२०.१ GPIO पिन र सेन्सर नियन्त्रण</h2>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/mcu"</span>

<span class="comment"># पिन घोषणा</span>
<span class="keyword">pin</span> led = <span class="class">Pin</span>(<span class="number">13</span>, <span class="class">OUTPUT</span>)
<span class="keyword">pin</span> button = <span class="class">Pin</span>(<span class="number">2</span>, <span class="class">INPUT_PULLUP</span>)

<span class="comment"># बटन थिच्दा बत्ती बाल्ने इभेन्ट</span>
button.<span class="function">on</span>(<span class="string">"change"</span>, state => {
    <span class="keyword">if</span> (state == <span class="class">LOW</span>) {
        led.<span class="function">write</span>(<span class="class">HIGH</span>)
        <span class="function">println</span>(<span class="string">"💡 बत्ती बल्यो!"</span>)
    } <span class="keyword">else</span> {
        led.<span class="function">write</span>(<span class="class">LOW</span>)
    }
})</code></pre>

  <h2>२०.२ १-कमाण्डमा चिपमा फ्ल्यास गर्ने कमाण्ड:</h2>
  <pre><code><span class="keyword">dolphin</span> flash main.dolphin --board esp32 --port COM3</code></pre>
</div>

<!-- CHAPTER 21 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २१ / CHAPTER 21</span>
    <h1 class="chapter-title">कमर्सियल स्मार्ट NVR प्रोजेक्ट (300-Channel Super NVR)</h1>
  </div>

  <h2>२१.१ ३००-क्यामेरा NVR को वास्तविक संरचना</h2>
  <p>
    Dolphin ले <code>D:\nvr\</code> मा ३०० वटा क्यामेरा एकैसाथ व्यवस्थापन गर्न सक्ने इन्टरप्राइज NVR प्रणाली बनाएको छ:
  </p>
  <ul>
    <li><strong>RTSP Relay Engine:</strong> प्रति क्यामेरा ०.०१% CPU लोडमा म्याट्रिक्स स्ट्रिम रिले।</li>
    <li><strong>Double-Click 1x1 Zoom:</strong> जुनसुकै क्यामेराको टाइलमा डबल-क्लिक गर्दा पूर्ण स्क्रिनमा जुम हुने र फेरि डबल-क्लिक गर्दा म्याट्रिक्समा फर्किने।</li>
    <li><strong>Hardware Acceleration & Video Recycling:</strong> भिडियो बन्द हुँदा ब्राउजर GPU मेमोरी तुरुन्तै सफा (Garbage Collect) हुने।</li>
    <li><strong>Circular Loop Recording:</strong> १०,००० GB भण्डारण भरिएपछि पुरानो भिडियो आफैं मेटिँदै नयाँ रेकर्ड हुने।</li>
  </ul>
</div>

<!-- CHAPTER 22 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २२ / CHAPTER 22</span>
    <h1 class="chapter-title">कमर्सियल राउटर, साइबर सेक्युरिटी र फायरवाल (RouterOS & Security)</h1>
  </div>

  <h2>२२.१ Dolphin RouterOS & Hotspot Vouchers</h2>
  <p>
    होटल र क्याफेहरूका लागि WiFi क्याप्टिभ पोर्टल, भौचर कोड प्रणाली, र ब्यान्डविथ लिमिटर (QoS) Dolphin बाटै चल्छ।
  </p>

  <h2>२२.२ <code>@dolphin/security</code> साइबर डिफेन्स सुइट</h2>
  <pre><code><span class="keyword">import</span> <span class="string">"@dolphin/security"</span>

<span class="keyword">var</span> firewall = <span class="class">Security</span>.<span class="function">Firewall</span>({
    ddos_protection: <span class="keyword">true</span>,
    anti_port_scan: <span class="keyword">true</span>,
    arp_guard: <span class="keyword">true</span>,
    block_malware_dns: <span class="keyword">true</span>
})

firewall.<span class="function">on</span>(<span class="string">"attack"</span>, incident => {
    <span class="function">println</span>(<span class="string">"🚨 Cyber Attack Detected: "</span> + incident.type + <span class="string">" from "</span> + incident.source_ip)
})</code></pre>
</div>

<!-- CHAPTER 23 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २३ / CHAPTER 23</span>
    <h1 class="chapter-title">१००+ युनिभर्सल हार्डवेयर प्रडक्ट्स ब्लुप्रिन्ट (Universal Appliance Strategy)</h1>
  </div>

  <h2>२३.१ एउटै हार्डवेयर बक्सबाट १००+ उत्पादनहरू निर्माण रणनीति:</h2>
  <p>
    चीनबाट केवल <strong>एउटै ₹५,००० को 4GB Android TV Box Motherboard (PCBA)</strong> मगाउने र एल्युमिनियम १U र्‍याक केसमा हालेर Dolphin सफ्टवेयर बदल्दै फरक-फरक प्रडक्टको रूपमा बेच्ने:
  </p>
  <table>
    <tr><th>उत्पादनको नाम</th><th>बिक्री मूल्य</th><th>सफ्टवेयर मोड</th></tr>
    <tr><td>📹 Enterprise CCTV NVR Pro</td><td>₹ २५,००० - ₹ ४५,०००</td><td>Dolphin NVR Engine</td></tr>
    <tr><td>📞 Telecom IP-PBX & Walkie-Talkie Server</td><td>₹ ३०,००० - ₹ ५०,०००</td><td>Titan PBX Core</td></tr>
    <tr><td>🎫 Smart Queue Management (QMS)</td><td>₹ २०,००० - ₹ ३५,०००</td><td>Dolphin UB Queue</td></tr>
    <tr><td>📶 Hotel WiFi Manager & RouterOS</td><td>₹ १५,००० - ₹ २५,०००</td><td>Dolphin Router Engine</td></tr>
    <tr><td>🔔 Automated School Period Bell Box</td><td>₹ १२,००० - ₹ १८,०००</td><td>Bikram Sambat Scheduler</td></tr>
  </table>
</div>

<!-- CHAPTER 24 -->
<div class="chapter">
  <div class="chapter-header">
    <span class="chapter-tag">अध्याय २४ / CHAPTER 24</span>
    <h1 class="chapter-title">डिप्लोयमेन्ट, अप्टिमाइजेसन र उत्पादन निर्देशिका (Production Deployment)</h1>
  </div>

  <h2>२४.१ उत्पादनका लागि १-क्लिक बाइनरी कम्पाइलेसन</h2>
  <pre><code><span class="keyword">dolphin</span> build backend/nvr_server.dolphin -o nvr_server.exe</code></pre>

  <h2>२४.२ २४/७ निरन्तर चलाउन अटो-स्टार्ट कन्फिगरेसन</h2>
  <p>
    उत्पादनमा सर्भर बन्द नहोस् भन्नाका लागि Windows Task Scheduler वा Linux Systemd Service मा Dolphin बाइनरीलाई सर्भिसको रूपमा दर्ता गर्नुहोस्।
  </p>

  <div class="callout callout-tip">
    <div class="callout-title">🎉 बधाई छ! (Congratulations!)</div>
    तपाईंले Dolphin Language Full-Stack को ०-लेभल आधारभूत ज्ञानदेखि एड्भान्स इन्टरप्राइज NVR, टाइटन बाइनरी प्रोटोकल, र हार्डवेयर एप्लायन्स निर्माणसम्मको सम्पूर्ण पाठ्यक्रम सफलतापूर्वक सम्पन्न गर्नुभएको छ! 🐬👑⚡💻💾🏢🕹️🎙️💎🚀✨
  </div>
</div>

</body>
</html>
"""

# Write HTML file
html_path = "D:\\dolphin_fullstack_master_book.html"
with open(html_path, "w", encoding="utf-8") as f:
    f.write(html_content)

print(f"Generated HTML book at: {html_path}")

# Target PDF path on Desktop
desktop_path = os.path.join(os.environ["USERPROFILE"], "Desktop")
pdf_target = os.path.join(desktop_path, "Dolphin_FullStack_Master_Tutorial_Book.pdf")

chrome_paths = [
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
]

browser_exe = None
for p in chrome_paths:
    if os.path.exists(p):
        browser_exe = p
        break

if browser_exe:
    print(f"Rendering PDF using: {browser_exe}")
    cmd = [
        browser_exe,
        "--headless",
        "--disable-gpu",
        "--no-pdf-header-footer",
        f"--print-to-pdf={pdf_target}",
        html_path
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if os.path.exists(pdf_target):
        size_kb = os.path.getsize(pdf_target) / 1024
        print(f"SUCCESS: PDF generated on Desktop at: {pdf_target} ({size_kb:.1f} KB)")
    else:
        print("Error: PDF file was not created. Stderr:", res.stderr)
else:
    print("Error: No browser found to render PDF.")
