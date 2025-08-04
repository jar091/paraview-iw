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
        self.skipCount = 5
        self.counters = [0, 0]

    def Initialize(self, vtkSelf):
        # Removes any previous role bindings so the state is clean.
        vtkSelf.ClearAllRoles()

        # add two trackers for orientation/position matrix events
        vtkSelf.AddTrackerRole("Viewer1")
        vtkSelf.AddTrackerRole("Viewer2")

    def HandleTracker(self, vtkSelf, role, sensor, matrix):
        rvProxy = GetActiveView()

        viewer = 1 if role == "Viewer1" else 2
        counterIdx = viewer - 1
        self.counters[counterIdx] += 1

        if self.counters[counterIdx] >= self.skipCount:
            self.counters[counterIdx] = 0
            # ViewerId should match one of the "ViewerId" attributes in pvx file
            print(f"    Updating eye matrix for viewer {viewer}")
            rvProxy.SetPropertyWithName("ViewerId", viewer)
            rvProxy.SetPropertyWithName("EyeTransformMatrix", matrix)
            rvProxy.UpdateVTKObjects()
