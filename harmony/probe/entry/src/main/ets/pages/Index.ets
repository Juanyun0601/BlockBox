import probe from 'libprobe.so';
import { hilog } from '@kit.PerformanceAnalysisKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { common } from '@kit.AbilityKit';
import { BusinessError } from '@kit.BasicServicesKit';

const DOMAIN: number = 0x3200;
const TAG: string = 'BlockBoxProbe';

@Entry
@Component
struct Index {
  @State report: string = '（还没跑任何探针）';
  @State glNote: string = '';
  private controller: XComponentController = new XComponentController();
  private collected: string = '';

  private append(title: string, text: string): void {
    this.collected += `\n----- ${title} -----\n${text}\n`;
    this.report = this.collected;
    hilog.info(DOMAIN, TAG, '%{public}s', `----- ${title} -----`);
  }

  private writeReport(): void {
    try {
      const ctx = getContext(this) as common.UIAbilityContext;
      const path = `${ctx.filesDir}/probe-report.txt`;
      const file = fs.openSync(path, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
      fs.writeSync(file.fd, this.collected);
      fs.closeSync(file);
      hilog.info(DOMAIN, TAG, '报告已写入 %{public}s', path);
      this.report += `\n报告文件：${path}\n`;
    } catch (e) {
      const err = e as BusinessError;
      hilog.error(DOMAIN, TAG, '写报告失败: %{public}s', JSON.stringify(err));
    }
  }

  build() {
    Column({ space: 12 }) {
      Text('方块盒子 · 鸿蒙运行时探针').fontSize(20).fontWeight(FontWeight.Bold)
      XComponent({ id: 'probeSurface', type: 'surface', controller: this.controller })
        .width('100%')
        .layoutWeight(1)
        .onLoad(() => {
          const id = this.controller.getXComponentSurfaceId();
          hilog.info(DOMAIN, TAG, 'XComponent surface id=%{public}s', id);
          // 不在 onLoad 里自动起 GL：同一块 surface 上先后建两套 EGL 上下文容易出问题，
          // 让用户手动选要跑哪条链路。
          this.glNote = '先点下方按钮，色块在动 = 原生 GL 能直接画进鸿蒙窗口';
        })
      Text(this.glNote).fontSize(12).fontColor('#666666')
      Row({ space: 8 }) {
        Button('基础环境').onClick(() => this.append('基础环境', probe.runBasic()))
        Button('JIT 内存').onClick(() => this.append('JIT 内存', probe.runMemory()))
        Button('外部程序').onClick(() => {
          const ctx = getContext(this) as common.UIAbilityContext;
          this.append('外部程序', probe.runExec(ctx.filesDir));
        })
        Button('导出报告').onClick(() => this.writeReport())
      }
      Row({ space: 8 }) {
        Button('EGL 测试').onClick(() => {
          const id = this.controller.getXComponentSurfaceId();
          this.append('EGL / GLES', probe.startGl(id));
        })
        Button('停 GL').onClick(() => this.append('停止 GL', probe.stopGl()))
      }
      Row({ space: 8 }) {
        Button('运行时链路').onClick(() => {
          const id = this.controller.getXComponentSurfaceId();
          this.append('运行时链路（libglfw + gl4es）', probe.startStack(id));
        })
        Button('停链路').onClick(() => this.append('停止链路', probe.stopStack()))
        Button('MobileGlues').onClick(() => {
          const id = this.controller.getXComponentSurfaceId();
          this.append('MobileGlues（GL 3.2 翻译层）', probe.startMobileGlues(id));
        })
        Button('停 MG').onClick(() => this.append('停止 MobileGlues', probe.stopMobileGlues()))
      }
      Row({ space: 8 }) {
        Button('起 JVM').onClick(() => {
          const ctx = getContext(this) as common.UIAbilityContext;
          const jdk = `${ctx.filesDir}/jdk/jre17`;
          const cp = `${ctx.filesDir}/probe.jar`;
          this.append('进程内 JVM', probe.runJvm(jdk, cp));
        })
      }
      Scroll() {
        Text(this.report).fontSize(11).fontColor('#333333').width('100%')
      }.layoutWeight(1).width('100%')
    }
    .padding(12)
    .width('100%')
    .height('100%')
  }
}
