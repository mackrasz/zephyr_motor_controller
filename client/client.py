import socket
import struct
import sys
import threading
from collections import deque

import pyqtgraph as pg
from PyQt6.QtCore import QThread, pyqtSignal
from PyQt6.QtWidgets import (
	QApplication,
	QFormLayout,
	QGridLayout,
	QGroupBox,
	QHBoxLayout,
	QLabel,
	QLineEdit,
	QMainWindow,
	QMessageBox,
	QPushButton,
	QSpinBox,
	QVBoxLayout,
	QWidget,
)

from model import MotorController


HIL_PACKET_FORMAT = "<iii"
HIL_PACKET_SIZE = struct.calcsize(HIL_PACKET_FORMAT)
STATE_SCALE = 100000.0
PLOT_HISTORY = 2500
PLOT_REFRESH_BATCH = 50


class TcpSampleWorker(QThread):
	sample_received = pyqtSignal(int)
	control_returned = pyqtSignal(int)
	state_received = pyqtSignal(float, float, float, float)
	connection_state_changed = pyqtSignal(bool, str)
	run_finished = pyqtSignal(str)

	def __init__(self, host: str, port: int, sample_limit: int | None = None) -> None:
		super().__init__()
		self._host = host
		self._port = port
		self._sample_limit = sample_limit
		self._stop_event = threading.Event()
		self._controller = MotorController()

	def stop(self) -> None:
		self._stop_event.set()

	def run(self) -> None:
		client_socket = None
		received_samples = 0

		try:
			self._controller.reset()
			client_socket = socket.create_connection((self._host, self._port), timeout=3.0)
			client_socket.settimeout(0.5)
			self.connection_state_changed.emit(True, f"Połączono z {self._host}:{self._port}")

			while not self._stop_event.is_set():
				packet = self._recv_exact(client_socket, HIL_PACKET_SIZE)
				if packet is None:
					continue

				value, server_rotations_raw, server_speed_raw = struct.unpack(HIL_PACKET_FORMAT, packet)
				server_rotations = server_rotations_raw / STATE_SCALE
				server_speed = server_speed_raw / STATE_SCALE
				self.sample_received.emit(value)
				received_samples += 1

				model_state = self._controller.get_state()
				response = self._to_int32(self._controller.step(value))
				self.control_returned.emit(response)
				self.state_received.emit(
					float(model_state[0]),
					float(model_state[1]),
					server_rotations,
					server_speed,
				)
				client_socket.sendall(struct.pack("<i", response))

				if self._sample_limit is not None and received_samples >= self._sample_limit:
					break

			if self._sample_limit is not None and received_samples >= self._sample_limit:
				self.run_finished.emit(f"Odebrano {received_samples} próbek i zamknięto połączenie.")
			elif self._stop_event.is_set():
				self.run_finished.emit("Połączenie zostało rozłączone.")
			else:
				self.run_finished.emit("Połączenie zostało zakończone przez serwer.")
		except OSError as exc:
			self.run_finished.emit(f"Błąd połączenia: {exc}")
		finally:
			if client_socket is not None:
				client_socket.close()

	def _recv_exact(self, client_socket: socket.socket, size: int) -> bytes | None:
		chunks = bytearray()

		while len(chunks) < size and not self._stop_event.is_set():
			try:
				chunk = client_socket.recv(size - len(chunks))
			except TimeoutError:
				if not chunks:
					return None
				continue

			if not chunk:
				raise ConnectionError("Serwer zamknął połączenie.")

			chunks.extend(chunk)

		return bytes(chunks) if len(chunks) == size else None

	def _to_int32(self, value: float | int) -> int:
		int_value = int(round(value))
		return max(-(2 ** 31), min((2 ** 31) - 1, int_value))


class HilSimulatorWindow(QMainWindow):
	def __init__(self) -> None:
		super().__init__()
		self._worker: TcpSampleWorker | None = None
		self._sample_numbers: deque[int] = deque(maxlen=PLOT_HISTORY)
		self._sample_values: deque[int] = deque(maxlen=PLOT_HISTORY)
		self._control_values: deque[int] = deque(maxlen=PLOT_HISTORY)
		self._rotation_values: deque[float] = deque(maxlen=PLOT_HISTORY)
		self._speed_values: deque[float] = deque(maxlen=PLOT_HISTORY)
		self._server_rotation_values: deque[float] = deque(maxlen=PLOT_HISTORY)
		self._server_speed_values: deque[float] = deque(maxlen=PLOT_HISTORY)
		self._sample_index = 0
		self._pending_plot_samples = 0

		self.setWindowTitle("HIL TCP Simulator")
		self.resize(960, 640)
		self._build_ui()

	def _build_ui(self) -> None:
		central_widget = QWidget()
		root_layout = QVBoxLayout(central_widget)
		plots_layout = QHBoxLayout()
		left_plots_layout = QVBoxLayout()
		right_plots_layout = QVBoxLayout()

		connection_group = QGroupBox("Połączenie TCP")
		connection_layout = QGridLayout(connection_group)

		self.host_input = QLineEdit("192.168.100.100")
		self.port_input = QSpinBox()
		self.port_input.setRange(1, 65535)
		self.port_input.setValue(1234)
		self.sample_limit_input = QSpinBox()
		self.sample_limit_input.setRange(1, 1000000)
		self.sample_limit_input.setValue(1000)

		self.toggle_button = QPushButton("Połącz")
		self.toggle_button.clicked.connect(self._toggle_continuous_connection)

		self.sample_button = QPushButton("Pobierz N próbek")
		self.sample_button.clicked.connect(self._start_limited_run)

		self.clear_button = QPushButton("Wyczyść wykres")
		self.clear_button.clicked.connect(self._clear_plot)

		connection_layout.addWidget(QLabel("Adres"), 0, 0)
		connection_layout.addWidget(self.host_input, 0, 1)
		connection_layout.addWidget(QLabel("Port"), 0, 2)
		connection_layout.addWidget(self.port_input, 0, 3)
		connection_layout.addWidget(QLabel("Liczba próbek"), 1, 0)
		connection_layout.addWidget(self.sample_limit_input, 1, 1)
		connection_layout.addWidget(self.toggle_button, 1, 2)
		connection_layout.addWidget(self.sample_button, 1, 3)
		connection_layout.addWidget(self.clear_button, 1, 4)

		status_group = QGroupBox("Stan")
		status_layout = QFormLayout(status_group)
		self.status_value = QLabel("Rozłączono")
		self.count_value = QLabel("0")
		status_layout.addRow("Status", self.status_value)
		status_layout.addRow("Odebrane próbki", self.count_value)

		self.plot_widget = pg.PlotWidget()
		self.plot_widget.setBackground("#101418")
		self.plot_widget.showGrid(x=True, y=True, alpha=0.25)
		self.plot_widget.setLabel("left", "Wartość")
		self.plot_widget.setLabel("bottom", "Numer próbki")
		self.plot_widget.setTitle("Próbki odebrane z serwera HIL")
		self.plot_curve = self.plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#4dd599", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#4dd599",
			symbolPen=pg.mkPen(color="#4dd599", width=1),
		)

		self.control_plot_widget = pg.PlotWidget()
		self.control_plot_widget.setBackground("#101418")
		self.control_plot_widget.showGrid(x=True, y=True, alpha=0.25)
		self.control_plot_widget.setLabel("left", "Wartość")
		self.control_plot_widget.setLabel("bottom", "Numer próbki")
		self.control_plot_widget.setTitle("Wartości zwracane przez MotorController.step()")
		self.control_plot_curve = self.control_plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#f4a261", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#f4a261",
			symbolPen=pg.mkPen(color="#f4a261", width=1),
		)

		self.state_speed_plot_widget = pg.PlotWidget()
		self.state_speed_plot_widget.setBackground("#101418")
		self.state_speed_plot_widget.showGrid(x=True, y=True, alpha=0.25)
		self.state_speed_plot_widget.setLabel("left", "Obr/s")
		self.state_speed_plot_widget.setLabel("bottom", "Numer próbki")
		self.state_speed_plot_widget.setTitle("Stan modelu: prędkość")
		self.state_speed_plot_widget.addLegend()
		self.state_speed_plot_curve = self.state_speed_plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#7bdff2", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#7bdff2",
			symbolPen=pg.mkPen(color="#7bdff2", width=1),
			name="Model",
		)
		self.server_speed_plot_curve = self.state_speed_plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#ff6b6b", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#ff6b6b",
			symbolPen=pg.mkPen(color="#ff6b6b", width=1),
			name="Serwer",
		)

		self.state_rotation_plot_widget = pg.PlotWidget()
		self.state_rotation_plot_widget.setBackground("#101418")
		self.state_rotation_plot_widget.showGrid(x=True, y=True, alpha=0.25)
		self.state_rotation_plot_widget.setLabel("left", "Obroty")
		self.state_rotation_plot_widget.setLabel("bottom", "Numer próbki")
		self.state_rotation_plot_widget.setTitle("Stan modelu: liczba obrotów")
		self.state_rotation_plot_widget.addLegend()
		self.state_rotation_plot_curve = self.state_rotation_plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#ffcf56", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#ffcf56",
			symbolPen=pg.mkPen(color="#ffcf56", width=1),
			name="Model",
		)
		self.server_rotation_plot_curve = self.state_rotation_plot_widget.plot(
			[],
			[],
			pen=pg.mkPen(color="#9b5de5", width=2),
			symbol="o",
			symbolSize=5,
			symbolBrush="#9b5de5",
			symbolPen=pg.mkPen(color="#9b5de5", width=1),
			name="Serwer",
		)

		left_plots_layout.addWidget(self.plot_widget, stretch=1)
		left_plots_layout.addWidget(self.control_plot_widget, stretch=1)
		right_plots_layout.addWidget(self.state_speed_plot_widget, stretch=1)
		right_plots_layout.addWidget(self.state_rotation_plot_widget, stretch=1)
		plots_layout.addLayout(left_plots_layout, stretch=1)
		plots_layout.addLayout(right_plots_layout, stretch=1)

		root_layout.addWidget(connection_group)
		root_layout.addWidget(status_group)
		root_layout.addLayout(plots_layout, stretch=1)

		self.setCentralWidget(central_widget)

	def _toggle_continuous_connection(self) -> None:
		if self._worker is not None:
			self._worker.stop()
			self.status_value.setText("Rozłączanie...")
			return

		self._start_worker(sample_limit=None)

	def _start_limited_run(self) -> None:
		self._start_worker(sample_limit=self.sample_limit_input.value())

	def _start_worker(self, sample_limit: int | None) -> None:
		if self._worker is not None:
			return

		host = self.host_input.text().strip()
		if not host:
			QMessageBox.warning(self, "Brak adresu", "Podaj adres IP lub nazwę hosta.")
			return

		self._worker = TcpSampleWorker(host, self.port_input.value(), sample_limit)
		self._worker.sample_received.connect(self._append_sample)
		self._worker.control_returned.connect(self._append_control_value)
		self._worker.state_received.connect(self._append_state_value)
		self._worker.connection_state_changed.connect(self._handle_connection_state)
		self._worker.run_finished.connect(self._handle_run_finished)
		self._worker.finished.connect(self._cleanup_worker)

		self._set_controls_enabled(False)
		self.toggle_button.setEnabled(True)
		self.toggle_button.setText("Rozłącz")
		self.status_value.setText("Łączenie...")
		self._worker.start()

	def _append_sample(self, value: int) -> None:
		self._sample_index += 1
		self._sample_numbers.append(self._sample_index)
		self._sample_values.append(value)
		self.count_value.setText(str(self._sample_index))
		self._refresh_plot()

	def _append_control_value(self, value: int) -> None:
		self._control_values.append(value)

	def _append_state_value(
		self,
		rotations: float,
		speed_rps: float,
		server_rotations: float,
		server_speed_rps: float,
	) -> None:
		self._rotation_values.append(rotations)
		self._speed_values.append(speed_rps)
		self._server_rotation_values.append(server_rotations)
		self._server_speed_values.append(server_speed_rps)
		self._pending_plot_samples += 1
		self._refresh_plot()

	def _handle_connection_state(self, is_connected: bool, message: str) -> None:
		self.status_value.setText(message)
		if is_connected:
			self.toggle_button.setText("Rozłącz")

	def _handle_run_finished(self, message: str) -> None:
		self._refresh_plot(force=True)
		self.status_value.setText(message)

	def _cleanup_worker(self) -> None:
		if self._worker is not None:
			self._worker.deleteLater()
			self._worker = None

		self._set_controls_enabled(True)
		self.toggle_button.setText("Połącz")

	def _clear_plot(self) -> None:
		self._sample_numbers.clear()
		self._sample_values.clear()
		self._control_values.clear()
		self._rotation_values.clear()
		self._speed_values.clear()
		self._server_rotation_values.clear()
		self._server_speed_values.clear()
		self._sample_index = 0
		self._pending_plot_samples = 0
		self.count_value.setText("0")
		self.plot_curve.setData([], [])
		self.control_plot_curve.setData([], [])
		self.state_speed_plot_curve.setData([], [])
		self.server_speed_plot_curve.setData([], [])
		self.state_rotation_plot_curve.setData([], [])
		self.server_rotation_plot_curve.setData([], [])

	def _refresh_plot(self, force: bool = False) -> None:
		if not force and self._pending_plot_samples < PLOT_REFRESH_BATCH:
			return

		self.plot_curve.setData(list(self._sample_numbers), list(self._sample_values))
		self.control_plot_curve.setData(list(self._sample_numbers), list(self._control_values))
		self.state_speed_plot_curve.setData(list(self._sample_numbers), list(self._speed_values))
		self.server_speed_plot_curve.setData(list(self._sample_numbers), list(self._server_speed_values))
		self.state_rotation_plot_curve.setData(list(self._sample_numbers), list(self._rotation_values))
		self.server_rotation_plot_curve.setData(list(self._sample_numbers), list(self._server_rotation_values))
		self._pending_plot_samples = 0

	def _set_controls_enabled(self, enabled: bool) -> None:
		self.host_input.setEnabled(enabled)
		self.port_input.setEnabled(enabled)
		self.sample_limit_input.setEnabled(enabled)
		self.sample_button.setEnabled(enabled)
		self.clear_button.setEnabled(enabled)


def main() -> int:
	pg.setConfigOptions(antialias=True)
	app = QApplication(sys.argv)
	window = HilSimulatorWindow()
	window.show()
	return app.exec()


if __name__ == "__main__":
	raise SystemExit(main())
