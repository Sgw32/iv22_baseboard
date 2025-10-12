#!/usr/bin/env python3
"""
IV-22 Baseboard PyQt5 Serial Tool

Features:
- Enumerate and select COM/serial ports
- Connect/Disconnect
- Send value via SETVAL or SETVNZ
- Send PWM via SETPWM
- Automated test: count 0→999 and back to 0 repeatedly

Protocol per firmware (uart_protocol.c):
- Payload ASCII, then '*' + 2-hex XOR of payload bytes, then '\n'
- Examples: "SETVAL:123*AB\n", "SETPWM:1000*??\n"

Dependencies: PyQt5, pyserial
  pip install PyQt5 pyserial
"""
import sys
import time
from dataclasses import dataclass

try:
    from PyQt5 import QtCore, QtGui, QtWidgets
except Exception as e:
    print("PyQt5 import failed. Install with: pip install PyQt5", file=sys.stderr)
    raise

try:
    import serial
    from serial.tools import list_ports
except Exception as e:
    print("pyserial import failed. Install with: pip install pyserial", file=sys.stderr)
    raise


def compute_crc_byte(payload: bytes) -> int:
    crc = 0
    for b in payload:
        crc ^= b
    return crc & 0xFF


def frame_command(payload: str) -> bytes:
    p = payload.encode('ascii')
    crc = compute_crc_byte(p)
    return p + f"*{crc:02X}\n".encode('ascii')


@dataclass
class SerialState:
    ser: serial.Serial = None
    is_connected: bool = False


class MainWindow(QtWidgets.QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("IV-22 Tester")
        self.resize(700, 420)

        self.state = SerialState()
        self._build_ui()
        self._wire_events()

        self.test_timer = QtCore.QTimer(self)
        self.test_timer.timeout.connect(self._on_test_tick)
        self.test_running = False
        self.test_value = 0
        self.test_direction = 1  # 1 up, -1 down

        self.refresh_ports()

    # UI
    def _build_ui(self):
        central = QtWidgets.QWidget(self)
        self.setCentralWidget(central)
        layout = QtWidgets.QVBoxLayout(central)

        # Port selection row
        row_port = QtWidgets.QHBoxLayout()
        self.cmb_port = QtWidgets.QComboBox()
        self.cmb_baud = QtWidgets.QComboBox()
        self.cmb_baud.addItems(["38400", "9600", "19200", "57600", "115200"])
        self.cmb_baud.setCurrentText("38400")
        self.btn_refresh = QtWidgets.QPushButton("Refresh")
        self.btn_connect = QtWidgets.QPushButton("Connect")
        self.btn_disconnect = QtWidgets.QPushButton("Disconnect")
        self.btn_disconnect.setEnabled(False)
        row_port.addWidget(QtWidgets.QLabel("Port:"))
        row_port.addWidget(self.cmb_port, 1)
        row_port.addWidget(QtWidgets.QLabel("Baud:"))
        row_port.addWidget(self.cmb_baud)
        row_port.addWidget(self.btn_refresh)
        row_port.addSpacing(12)
        row_port.addWidget(self.btn_connect)
        row_port.addWidget(self.btn_disconnect)
        layout.addLayout(row_port)

        # Command group
        grp_cmd = QtWidgets.QGroupBox("Send Commands")
        cmd_layout = QtWidgets.QGridLayout(grp_cmd)

        self.rad_setval = QtWidgets.QRadioButton("SETVAL")
        self.rad_setvnz = QtWidgets.QRadioButton("SETVNZ (hide zeros)")
        self.rad_setval.setChecked(True)

        self.spin_value = QtWidgets.QDoubleSpinBox()
        self.spin_value.setRange(-9999.0, 9999.0)
        self.spin_value.setDecimals(3)
        self.spin_value.setSingleStep(0.1)
        self.btn_send_value = QtWidgets.QPushButton("Send Value")

        self.spin_pwm = QtWidgets.QSpinBox()
        self.spin_pwm.setRange(0, 65535)
        self.btn_send_pwm = QtWidgets.QPushButton("Send PWM")

        row = 0
        cmd_layout.addWidget(self.rad_setval, row, 0)
        cmd_layout.addWidget(self.rad_setvnz, row, 1)
        row += 1
        cmd_layout.addWidget(QtWidgets.QLabel("Value:"), row, 0)
        cmd_layout.addWidget(self.spin_value, row, 1)
        cmd_layout.addWidget(self.btn_send_value, row, 2)
        row += 1
        cmd_layout.addWidget(QtWidgets.QLabel("PWM:"), row, 0)
        cmd_layout.addWidget(self.spin_pwm, row, 1)
        cmd_layout.addWidget(self.btn_send_pwm, row, 2)
        layout.addWidget(grp_cmd)

        # Test group
        grp_test = QtWidgets.QGroupBox("Automated Test: Count 0→999→0")
        test_layout = QtWidgets.QGridLayout(grp_test)
        self.spin_interval = QtWidgets.QSpinBox()
        self.spin_interval.setRange(10, 5000)
        self.spin_interval.setValue(150)
        self.lbl_preview = QtWidgets.QLabel("Preview: 000")
        self.btn_test_start = QtWidgets.QPushButton("Start Test")
        self.btn_test_stop = QtWidgets.QPushButton("Stop Test")
        self.btn_test_stop.setEnabled(False)
        self.chk_use_vnz = QtWidgets.QCheckBox("Use SETVNZ for test")
        self.chk_use_vnz.setChecked(False)

        r = 0
        test_layout.addWidget(QtWidgets.QLabel("Interval (ms):"), r, 0)
        test_layout.addWidget(self.spin_interval, r, 1)
        test_layout.addWidget(self.chk_use_vnz, r, 2)
        r += 1
        test_layout.addWidget(self.lbl_preview, r, 0)
        test_layout.addWidget(self.btn_test_start, r, 1)
        test_layout.addWidget(self.btn_test_stop, r, 2)
        layout.addWidget(grp_test)

        # Log
        self.txt_log = QtWidgets.QPlainTextEdit()
        self.txt_log.setReadOnly(True)
        layout.addWidget(self.txt_log, 1)

        # Status bar
        self.status = self.statusBar()

    def _wire_events(self):
        self.btn_refresh.clicked.connect(self.refresh_ports)
        self.btn_connect.clicked.connect(self.connect_port)
        self.btn_disconnect.clicked.connect(self.disconnect_port)
        self.btn_send_value.clicked.connect(self.send_value)
        self.btn_send_pwm.clicked.connect(self.send_pwm)
        self.btn_test_start.clicked.connect(self.start_test)
        self.btn_test_stop.clicked.connect(self.stop_test)

    # Serial helpers
    def refresh_ports(self):
        current = self.cmb_port.currentText()
        self.cmb_port.clear()
        ports = list(list_ports.comports())
        # Sort by name for consistency
        ports.sort(key=lambda p: p.device)
        for p in ports:
            self.cmb_port.addItem(p.device)
        if current:
            idx = self.cmb_port.findText(current)
            if idx >= 0:
                self.cmb_port.setCurrentIndex(idx)
        self.status.showMessage(f"Found {len(ports)} ports")

    def connect_port(self):
        if self.state.is_connected:
            return
        port = self.cmb_port.currentText()
        if not port:
            self._log("No port selected")
            return
        try:
            baud = int(self.cmb_baud.currentText())
            ser = serial.Serial(port=port, baudrate=baud, timeout=0.05)
            # Apply small DTR/RTS toggle in case target expects it
            ser.reset_input_buffer()
            ser.reset_output_buffer()
            self.state.ser = ser
            self.state.is_connected = True
            self.btn_connect.setEnabled(False)
            self.btn_disconnect.setEnabled(True)
            self.status.showMessage(f"Connected to {port}")
            self._log(f"Connected: {port}")
        except Exception as e:
            self._log(f"Connect error: {e}")
            self.status.showMessage("Connect failed")

    def disconnect_port(self):
        self.stop_test()
        if self.state.ser:
            try:
                self.state.ser.close()
            except Exception:
                pass
        self.state = SerialState()
        self.btn_connect.setEnabled(True)
        self.btn_disconnect.setEnabled(False)
        self.status.showMessage("Disconnected")
        self._log("Disconnected")

    def send_raw_payload(self, payload: str):
        if not self.state.is_connected or not self.state.ser:
            self._log("Not connected")
            return False
        framed = frame_command(payload)
        try:
            self.state.ser.write(framed)
            # Optional read for echo/response (not defined in firmware)
            self._log(f"-> {payload}")
            return True
        except Exception as e:
            self._log(f"Send error: {e}")
            return False

    # Commands
    def send_value(self):
        v = self.spin_value.value()
        cmd = f"SETVNZ:{v:.3f}" if self.rad_setvnz.isChecked() else f"SETVAL:{v:.3f}"
        self.send_raw_payload(cmd)

    def send_pwm(self):
        pwm = self.spin_pwm.value()
        cmd = f"SETPWM:{pwm}"
        self.send_raw_payload(cmd)

    # Test run
    def start_test(self):
        if not self.state.is_connected:
            self._log("Connect first")
            return
        if self.test_running:
            return
        self.test_value = 0
        self.test_direction = 1
        self.test_timer.start(self.spin_interval.value())
        self.test_running = True
        self.btn_test_start.setEnabled(False)
        self.btn_test_stop.setEnabled(True)
        self._log("Test started")

    def stop_test(self):
        if self.test_running:
            self.test_timer.stop()
            self.test_running = False
            self.btn_test_start.setEnabled(True)
            self.btn_test_stop.setEnabled(False)
            self._log("Test stopped")

    def _on_test_tick(self):
        # Format preview as 3 digits with leading zeros
        preview = f"{self.test_value:03d}"
        self.lbl_preview.setText(f"Preview: {preview}")
        # Choose command kind
        use_vnz = self.chk_use_vnz.isChecked()
        cmd = f"SETVNZ:{self.test_value}" if use_vnz else f"SETVAL:{self.test_value}"
        ok = self.send_raw_payload(cmd)
        if not ok:
            self.stop_test()
            return

        # Update next value and bounce 0↔999
        self.test_value += self.test_direction
        if self.test_value >= 999:
            self.test_value = 999
            self.test_direction = -1
        elif self.test_value <= 0:
            self.test_value = 0
            self.test_direction = 1

    # Utils
    def _log(self, msg: str):
        t = time.strftime('%H:%M:%S')
        self.txt_log.appendPlainText(f"[{t}] {msg}")

    def closeEvent(self, event: QtGui.QCloseEvent) -> None:
        try:
            self.stop_test()
            if self.state.ser and self.state.ser.is_open:
                self.state.ser.close()
        finally:
            event.accept()


def main():
    app = QtWidgets.QApplication(sys.argv)
    w = MainWindow()
    w.show()
    sys.exit(app.exec_())


if __name__ == '__main__':
    main()
