$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new()

$workspace = 'D:\32project\车子测试\08，实现红外循迹的功能'
$sourceDocx = 'C:\Users\14336\Desktop\赛道2第八组黄业嵩 纸质.docx'
$outputDocx = Join-Path $workspace '赛道2第八组黄业嵩_整理版.docx'
$tempRoot = Join-Path $workspace '__report_build'
$extractDir = Join-Path $tempRoot 'unzipped'

if (Test-Path -LiteralPath $tempRoot) {
    Remove-Item -LiteralPath $tempRoot -Recurse -Force
}

New-Item -ItemType Directory -Path $extractDir | Out-Null
Copy-Item -LiteralPath $sourceDocx -Destination (Join-Path $tempRoot 'report.zip')
Expand-Archive -LiteralPath (Join-Path $tempRoot 'report.zip') -DestinationPath $extractDir -Force

$documentXmlPath = Join-Path $extractDir 'word\document.xml'
[xml]$xml = Get-Content -LiteralPath $documentXmlPath -Raw -Encoding UTF8

$nsUri = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
$ns = New-Object System.Xml.XmlNamespaceManager($xml.NameTable)
$ns.AddNamespace('w', $nsUri)

function Get-ParagraphText {
    param([System.Xml.XmlNode]$Paragraph)

    $texts = $Paragraph.SelectNodes('.//w:t', $ns) | ForEach-Object { $_.'#text' }
    return ($texts -join '')
}

function Get-BodyParagraphs {
    return $xml.SelectNodes('//w:body/w:p', $ns)
}

function Find-Paragraph {
    param(
        [string]$Text,
        [int]$Occurrence = 1
    )

    $count = 0
    foreach ($p in Get-BodyParagraphs) {
        if ((Get-ParagraphText $p).Trim() -eq $Text.Trim()) {
            $count++
            if ($count -eq $Occurrence) {
                return $p
            }
        }
    }

    throw "未找到段落: $Text"
}

function Remove-Nodes-Between {
    param(
        [System.Xml.XmlNode]$StartNode,
        [System.Xml.XmlNode]$EndNode
    )

    $node = $StartNode.NextSibling
    while ($null -ne $node -and $node -ne $EndNode) {
        $next = $node.NextSibling
        $node.ParentNode.RemoveChild($node) | Out-Null
        $node = $next
    }
}

function New-Paragraph {
    param(
        [string]$Text = '',
        [ValidateSet('left', 'center', 'right')]
        [string]$Align = 'left',
        [string]$AsciiFont = 'Times New Roman',
        [string]$EastAsiaFont = '宋体',
        [int]$Size = 24,
        [switch]$Bold,
        [int]$Before = 0,
        [int]$After = 0,
        [int]$LeftIndent = 0,
        [string]$Shading = '',
        [switch]$KeepLines
    )

    $p = $xml.CreateElement('w', 'p', $nsUri)
    $pPr = $xml.CreateElement('w', 'pPr', $nsUri)

    if ($Align) {
        $jc = $xml.CreateElement('w', 'jc', $nsUri)
        $jc.SetAttribute('val', $nsUri, $Align)
        $pPr.AppendChild($jc) | Out-Null
    }

    if ($Before -gt 0 -or $After -gt 0) {
        $spacing = $xml.CreateElement('w', 'spacing', $nsUri)
        if ($Before -gt 0) {
            $spacing.SetAttribute('before', $nsUri, [string]$Before)
        }
        if ($After -gt 0) {
            $spacing.SetAttribute('after', $nsUri, [string]$After)
        }
        $pPr.AppendChild($spacing) | Out-Null
    }

    if ($LeftIndent -gt 0) {
        $ind = $xml.CreateElement('w', 'ind', $nsUri)
        $ind.SetAttribute('left', $nsUri, [string]$LeftIndent)
        $pPr.AppendChild($ind) | Out-Null
    }

    if ($Shading) {
        $shd = $xml.CreateElement('w', 'shd', $nsUri)
        $shd.SetAttribute('val', $nsUri, 'clear')
        $shd.SetAttribute('color', $nsUri, 'auto')
        $shd.SetAttribute('fill', $nsUri, $Shading)
        $pPr.AppendChild($shd) | Out-Null
    }

    if ($KeepLines) {
        $keepLinesNode = $xml.CreateElement('w', 'keepLines', $nsUri)
        $pPr.AppendChild($keepLinesNode) | Out-Null
    }

    $p.AppendChild($pPr) | Out-Null

    if ($Text -ne '') {
        $r = $xml.CreateElement('w', 'r', $nsUri)
        $rPr = $xml.CreateElement('w', 'rPr', $nsUri)

        $rFonts = $xml.CreateElement('w', 'rFonts', $nsUri)
        $rFonts.SetAttribute('ascii', $nsUri, $AsciiFont)
        $rFonts.SetAttribute('hAnsi', $nsUri, $AsciiFont)
        $rFonts.SetAttribute('eastAsia', $nsUri, $EastAsiaFont)
        $rPr.AppendChild($rFonts) | Out-Null

        if ($Bold) {
            $b = $xml.CreateElement('w', 'b', $nsUri)
            $rPr.AppendChild($b) | Out-Null
        }

        $sz = $xml.CreateElement('w', 'sz', $nsUri)
        $sz.SetAttribute('val', $nsUri, [string]$Size)
        $rPr.AppendChild($sz) | Out-Null

        $szCs = $xml.CreateElement('w', 'szCs', $nsUri)
        $szCs.SetAttribute('val', $nsUri, [string]$Size)
        $rPr.AppendChild($szCs) | Out-Null

        $r.AppendChild($rPr) | Out-Null

        $t = $xml.CreateElement('w', 't', $nsUri)
        $t.SetAttribute('space', 'http://www.w3.org/XML/1998/namespace', 'preserve')
        $t.InnerText = $Text
        $r.AppendChild($t) | Out-Null

        $p.AppendChild($r) | Out-Null
    }

    return ,$p
}

function Insert-After {
    param(
        [System.Xml.XmlNode]$Anchor,
        [System.Collections.IEnumerable]$Paragraphs
    )

    $nodes = New-Object System.Collections.Generic.List[System.Xml.XmlNode]
    foreach ($item in $Paragraphs) {
        if ($null -eq $item) {
            continue
        }
        if ($item -is [System.Xml.XmlNode]) {
            $nodes.Add($item)
            continue
        }
        if ($item -is [System.Array]) {
            foreach ($subItem in $item) {
                if ($subItem -is [System.Xml.XmlNode]) {
                    $nodes.Add($subItem)
                }
            }
            continue
        }
        throw "无法识别的段落对象类型: $($item.GetType().FullName)"
    }

    $current = $Anchor
    foreach ($paragraph in $nodes) {
        $current.ParentNode.InsertAfter($paragraph, $current) | Out-Null
        $current = $paragraph
    }
}

function Insert-Before {
    param(
        [System.Xml.XmlNode]$Anchor,
        [System.Collections.IEnumerable]$Paragraphs
    )

    $nodes = New-Object System.Collections.Generic.List[System.Xml.XmlNode]
    foreach ($item in $Paragraphs) {
        if ($null -eq $item) {
            continue
        }
        if ($item -is [System.Xml.XmlNode]) {
            $nodes.Add($item)
            continue
        }
        if ($item -is [System.Array]) {
            foreach ($subItem in $item) {
                if ($subItem -is [System.Xml.XmlNode]) {
                    $nodes.Add($subItem)
                }
            }
            continue
        }
        throw "无法识别的段落对象类型: $($item.GetType().FullName)"
    }

    foreach ($paragraph in $nodes) {
        $Anchor.ParentNode.InsertBefore($paragraph, $Anchor) | Out-Null
    }
}

function New-CodeBlockParagraphs {
    param([string[]]$Lines)

    $paragraphs = @()
    foreach ($line in $Lines) {
        $paragraphs += ,(New-Paragraph -Text $line -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 21 -LeftIndent 520 -Shading 'F6F8FA' -KeepLines)
    }
    return $paragraphs
}

function New-NormalParagraphs {
    param([string[]]$Lines)

    $paragraphs = @()
    foreach ($line in $Lines) {
        $paragraphs += ,(New-Paragraph -Text $line -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 24 -After 60)
    }
    return $paragraphs
}

$body = $xml.SelectSingleNode('//w:body', $ns)

# 1. 重做封面
$firstSectionBreak = $null
foreach ($p in Get-BodyParagraphs) {
    if ($null -ne $p.SelectSingleNode('./w:pPr/w:sectPr', $ns)) {
        $firstSectionBreak = $p
        break
    }
}

if ($null -eq $firstSectionBreak) {
    throw '未找到封面后的分节符段落'
}

while ($body.FirstChild -ne $firstSectionBreak) {
    $body.RemoveChild($body.FirstChild) | Out-Null
}

$coverParagraphs = @(
    (New-Paragraph -Text '' -Align center -After 280),
    (New-Paragraph -Text '课程设计报告' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '黑体' -Size 64 -Bold -After 180),
    (New-Paragraph -Text '赛道二' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '黑体' -Size 34 -Bold -After 120),
    (New-Paragraph -Text '────────────────────────' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 28 -After 180),
    (New-Paragraph -Text '基于 STM32 的智能 PID 调速循迹小车' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '黑体' -Size 40 -Bold -After 120),
    (New-Paragraph -Text '红外循迹控制系统设计与实现' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 30 -After 520),
    (New-Paragraph -Text '专业：电气工程及其自动化' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 28 -After 120),
    (New-Paragraph -Text '组别：第八组' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 28 -After 120),
    (New-Paragraph -Text '成员：黄业嵩（组长）、郑影桐、郑嘉宾' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 28 -After 120),
    (New-Paragraph -Text '日期：2026年4月' -Align center -AsciiFont 'Times New Roman' -EastAsiaFont '宋体' -Size 28 -After 0)
)
Insert-Before -Anchor $firstSectionBreak -Paragraphs $coverParagraphs

# 2. 替换 5.1 主程序思路图
$section51 = Find-Paragraph -Text '5.1 主程序思路图' -Occurrence 2
$section52 = Find-Paragraph -Text '5.2 PID算法流程图' -Occurrence 2
Remove-Nodes-Between -StartNode $section51 -EndNode $section52

$flow51 = @(
    (New-Paragraph -Text '主程序采用“中断置位、主循环执行”的结构，先完成系统初始化，再按 10 ms 节拍触发控制算法，整体逻辑如图 5-1 所示。' -After 80),
    (New-Paragraph -Text '图5-1 主程序思路图' -Align center -EastAsiaFont '黑体' -Size 24 -Bold -After 80),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 1. 系统上电，进入主函数 main │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────▼───────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 2. 初始化 SysTick / PWM / Car │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────▼───────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 3. 设置目标速度 TARGET_SPEED  │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────▼───────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 4. 进入 while(1) 主循环       │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────▼───────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 5. controlFlag 是否被置位？   │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└───────┬────────────────┬─────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │ 否             │ 是' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │                ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      ┌────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      │ controlFlag = 0    │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      │ 调用Car_PID_Control │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      └──────────┬─────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        └─────────────────┴──────────→ 返回主循环' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '该流程图对应 User/main.c 中的主函数结构，能够体现初始化、等待节拍和执行控制算法三个关键阶段。' -After 80)
)
Insert-After -Anchor $section51 -Paragraphs $flow51

# 3. 替换 5.2 PID 算法流程图
$section52 = Find-Paragraph -Text '5.2 PID算法流程图' -Occurrence 2
$section53 = Find-Paragraph -Text '5.3 系统软件' -Occurrence 2
Remove-Nodes-Between -StartNode $section52 -EndNode $section53

$flow52 = @(
    (New-Paragraph -Text '控制算法以 10 ms 为调度节拍，内部再按 50 ms 完成速度计算与速度 PID 更新，同时每个控制周期都执行循迹修正，整体逻辑如图 5-2 所示。' -After 80),
    (New-Paragraph -Text '图5-2 PID算法流程图' -Align center -EastAsiaFont '黑体' -Size 24 -Bold -After 80),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 1. SysTick 10ms 中断置位标志  │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 2. 主循环调用 Car_PID_Control │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 3. 读取左右编码器并累加计数    │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 4. sampleTickCount 达到 50ms？ │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└───────┬────────────────┬─────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │ 否             │ 是' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │                ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      ┌────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      │ 计算实际速度并滤波 │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      │ 左右轮速度 PID 输出 │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      │ 按周期刷新 OLED     │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        │      └──────────┬─────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '        └─────────────────┴──────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '                                          ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 5. 读取循迹偏差并执行 Track PID │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 6. 合成左右轮 PWM 并进行限幅    │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────┬───────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '               ▼' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '┌──────────────────────────────┐' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '│ 7. 输出到电机，完成本次控制周期  │' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '└──────────────────────────────┘' -AsciiFont 'Consolas' -EastAsiaFont '新宋体' -Size 22 -Align center),
    (New-Paragraph -Text '该图与 Hardware/Car.c 中的控制函数一致，突出“速度闭环 + 循迹修正”的双环协同控制思路。' -After 80)
)
Insert-After -Anchor $section52 -Paragraphs $flow52

# 4. 在 5.3 末尾补核心代码节选
$section60 = Find-Paragraph -Text '6. 测试方案' -Occurrence 2
$marker = $null
foreach ($p in Get-BodyParagraphs) {
    $text = (Get-ParagraphText $p).Trim()
    if ($text -eq '核心代码节选（仅保留关键实现）') {
        $marker = $p
        break
    }
}
if ($null -ne $marker) {
    Remove-Nodes-Between -StartNode $marker -EndNode $section60
    $marker.ParentNode.RemoveChild($marker) | Out-Null
}

$mainCode = @(
'volatile uint8_t controlFlag = 0;',
'',
'int main(void)',
'{',
'    SysTick_Init();',
'    PWM_Init();',
'    Car_Init();',
'    Car_SetBaseSpeedCmS(TARGET_SPEED_CM_S);',
'',
'    while (1)',
'    {',
'        if (controlFlag)',
'        {',
'            controlFlag = 0;',
'            Car_PID_Control();',
'        }',
'    }',
'}'
)

$carPidCode = @(
'void Car_PID_Control(void)',
'{',
'    int16_t trackAdjust;',
'    int16_t finalLeft, finalRight;',
'',
'    leftAccum += (int16_t)(-Encoder_GetLeftSpeed());',
'    rightAccum += Encoder_GetRightSpeed();',
'    sampleTickCount++;',
'',
'    if (sampleTickCount >= SPEED_SAMPLE_TICKS)',
'    {',
'        sampleTickCount = 0;',
'        leftMeasure = Car_AbsCounts(leftAccum);',
'        rightMeasure = Car_AbsCounts(rightAccum);',
'        leftAccum = 0;',
'        rightAccum = 0;',
'',
'        leftSpeedCmS = Car_UpdateFilteredSpeed(leftSpeedCmS,',
'            COUNTS_PER_SAMPLE_TO_CM_S((float)leftMeasure));',
'        rightSpeedCmS = Car_UpdateFilteredSpeed(rightSpeedCmS,',
'            COUNTS_PER_SAMPLE_TO_CM_S((float)rightMeasure));',
'',
'        leftPWM = Car_CalcWheelPWM(&leftPID, leftSpeedCmS, leftPWM);',
'        rightPWM = Car_CalcWheelPWM(&rightPID, rightSpeedCmS, rightPWM);',
'    }',
'',
'    trackAdjust = Car_CalcTrackAdjustPWM();',
'    finalLeft = leftPWM - trackAdjust;',
'    finalRight = rightPWM + trackAdjust;',
'',
'    if (finalLeft < 0) finalLeft = 0;',
'    if (finalRight < 0) finalRight = 0;',
'    if (finalLeft > MAX_RUN_PWM) finalLeft = MAX_RUN_PWM;',
'    if (finalRight > MAX_RUN_PWM) finalRight = MAX_RUN_PWM;',
'',
'    Motor_L_SetSpeed(finalLeft);',
'    Motor_R_SetSpeed(finalRight);',
'}'
)

$trackCode = @(
'int16_t Tracking_GetDeviation(void)',
'{',
'    uint8_t state = Tracking_GetState();',
'',
'    if (state == 0x00)',
'    {',
'        return lastValidDeviation;',
'    }',
'',
'    int16_t deviation = Tracking_GetDeviationFromState(state);',
'    lastValidDeviation = deviation;',
'',
'    return deviation;',
'}'
)

$softwareAdditions = @()
$softwareAdditions += ,(New-Paragraph -Text '' -After 120)
$softwareAdditions += ,(New-Paragraph -Text '核心代码节选（仅保留关键实现）' -EastAsiaFont '黑体' -Size 28 -Bold -After 100)
$softwareAdditions += ,(New-Paragraph -Text '为避免在报告中堆砌全部源代码，下文仅展示主函数、控制核心函数与循迹偏差处理函数三段关键实现，用于说明系统的软件设计思路。' -After 120)
$softwareAdditions += ,(New-Paragraph -Text '代码5-1 主函数 main()' -EastAsiaFont '黑体' -Size 24 -Bold -After 80)
foreach ($p in (New-CodeBlockParagraphs -Lines $mainCode)) { $softwareAdditions += ,$p }
$softwareAdditions += ,(New-Paragraph -Text '该函数完成系统初始化，并在主循环中等待 10 ms 控制节拍，再调用控制核心函数实现整车闭环控制。' -After 120)
$softwareAdditions += ,(New-Paragraph -Text '代码5-2 控制核心函数 Car_PID_Control()' -EastAsiaFont '黑体' -Size 24 -Bold -After 80)
foreach ($p in (New-CodeBlockParagraphs -Lines $carPidCode)) { $softwareAdditions += ,$p }
$softwareAdditions += ,(New-Paragraph -Text '该函数同时完成编码器测速、速度滤波、左右轮速度 PID、循迹 PID 以及电机 PWM 合成，是整车控制的核心。' -After 120)
$softwareAdditions += ,(New-Paragraph -Text '代码5-3 循迹偏差处理函数 Tracking_GetDeviation()' -EastAsiaFont '黑体' -Size 24 -Bold -After 80)
foreach ($p in (New-CodeBlockParagraphs -Lines $trackCode)) { $softwareAdditions += ,$p }
$softwareAdditions += ,(New-Paragraph -Text '该函数在全离线状态下保持上一次有效偏差值，可避免小车瞬时丢线后立即直行，从而提升循迹稳定性。' -After 120)

Insert-Before -Anchor $section60 -Paragraphs $softwareAdditions

$settings = New-Object System.Xml.XmlWriterSettings
$settings.Encoding = [System.Text.UTF8Encoding]::new($false)
$settings.Indent = $false
$settings.NewLineHandling = [System.Xml.NewLineHandling]::None

$writer = [System.Xml.XmlWriter]::Create($documentXmlPath, $settings)
$xml.Save($writer)
$writer.Dispose()

if (Test-Path -LiteralPath $outputDocx) {
    Remove-Item -LiteralPath $outputDocx -Force
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::CreateFromDirectory($extractDir, $outputDocx)

Write-Output "已生成: $outputDocx"







