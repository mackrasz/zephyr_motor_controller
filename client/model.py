import numpy as np


ENCODER_PULSES_PER_REV = 3600


class MotorController:
    def __init__(self, max_speed=10.0, tau = 2.0):
        self.dt = 2e-3
        
        gain = max_speed/self.dt/100

        self.A = np.array(
            [
                [0.0, 1.0],
                [0.0, -tau],
            ],
            dtype=float,
        )
        self.B = np.array([0.0, gain], dtype=float)

        self.Ad = np.eye(2, dtype=float) + self.dt * self.A
        self.Bd = self.dt * self.B

        self.reset()

    def reset(self):
        self.state = np.zeros(2, dtype=float)
        self.position_rev = 0.0

    def step(self, control):
        control = float(control) / 1000.0
        self.state = self.Ad @ self.state + self.Bd * control
        self.position_rev = self.state[0]
        return int(round(self.state[0] * ENCODER_PULSES_PER_REV))

    def get_state(self):
        return self.state


class MotorModel(MotorController):
    pass
