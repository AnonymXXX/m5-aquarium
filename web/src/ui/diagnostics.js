// Shown only when no tilt sensor delivers data, so the user (or an issue report) can see why.

export function createDiagnostics(el, { sensorAlive }) {
  let shown = false
  setTimeout(() => {
    if (sensorAlive()) return
    shown = true
    el.hidden = false
    el.textContent = [
      '读不到手机倾斜，歪手机倒不出鱼食（长按可复制下面的信息）',
      `安全页面：${window.isSecureContext ? '是' : '否'}；加速度事件：${'DeviceMotionEvent' in window ? '有接口，无数据' : '无接口'}；方向事件：${'DeviceOrientationEvent' in window ? '有接口，无数据' : '无接口'}`,
      `蓝牙：${navigator.bluetooth ? '支持' : '不支持（要用安卓 Chrome）'}`,
      `浏览器：${navigator.userAgent}`,
    ].join('\n')
  }, 3000)

  return {
    /** Call when sensor data shows up. */
    hide() { if (shown) { shown = false; el.hidden = true } },
    fatal(message) { el.hidden = false; el.textContent = message },
  }
}
