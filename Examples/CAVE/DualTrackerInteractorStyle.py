from paraview.simple import *
# The import below is needed so that references to vtkSelf in this
# module are recognized as instances of vtkSMVRInteratorStyleProxy.
from paraview.incubator import vtkPVIncubatorCAVEInteractionStyles
from paraview.incubator.pythoninteractorbase import PythonInteractorBase


def create_interactor_style():
    return DualTracker()


class DualTracker(PythonInteractorBase):
    def __init__(self):
        # Only update every skipCount events, per tracker role
        # Increase to throttle rendering if performance is not
        # satisfactory.
        self.skipCount = 10
        self.counters = [0, 0]

    def Initialize(self, vtkSelf):
        # Removes any previous role bindings so the state is clean.
        vtkSelf.ClearAllRoles()

        # add two trackers for orientation/position matrix events
        vtkSelf.AddTrackerRole("ViewerZero")
        vtkSelf.AddTrackerRole("ViewerOne")

    def HandleTracker(self, vtkSelf, role, sensor, matrix):
        rvProxy = GetActiveView()

        viewer = 0 if role == "ViewerZero" else 1
        self.counters[viewer] += 1

        if self.counters[viewer] >= self.skipCount:
            self.counters[viewer] = 0
            rvProxy.SetPropertyWithName("ViewerId", viewer)
            rvProxy.SetPropertyWithName("EyeTransformMatrix", matrix)
            rvProxy.UpdateVTKObjects()
