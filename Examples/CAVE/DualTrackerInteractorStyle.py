from paraview.simple import *
# The import below is needed so that references to vtkSelf in this
# module are recognized as instances of vtkSMVRInteratorStyleProxy.
from paraview.incubator import vtkPVIncubatorCAVEInteractionStyles
from paraview.incubator.pythoninteractorbase import PythonInteractorBase


def create_interactor_style():
    return DualTracker()


class DualTracker(PythonInteractorBase):
    def __init__(self):
        pass

    def Initialize(self, vtkSelf):
        # Removes any previous role bindings so the state is clean.
        vtkSelf.ClearAllRoles()

        # add two trackers for orientation/position matrix events
        vtkSelf.AddTrackerRole("ViewerOne")
        vtkSelf.AddTrackerRole("ViewerTwo")

    def HandleTracker(self, vtkSelf, role, sensor, matrix):
        rvProxy = GetActiveView()

        if role == "ViewerOne":
            rvProxy.SetPropertyWithName("ViewerId", 1)
        elif role == "ViewerTwo":
            rvProxy.SetPropertyWithName("ViewerId", 2)

        rvProxy.SetPropertyWithName("EyeTransformMatrix", matrix)
        rvProxy.UpdateVTKObjects()
