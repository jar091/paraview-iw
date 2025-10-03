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
        self.viewer1Matrix = []
        self.viewer2Matrix = []

    def Initialize(self, vtkSelf):
        # Removes any previous role bindings so the state is clean.
        vtkSelf.ClearAllRoles()

        # add two trackers for orientation/position matrix events
        vtkSelf.AddTrackerRole("Viewer")

    # def Update(self, vtkSelf):
    #     rvProxy = GetActiveView()
    #     bothViews = [*self.viewer1Matrix, *self.viewer2Matrix]
    #     rvProxy.SetPropertyWithName("IndependentViewers", bothViews)
    #     rvProxy.UpdateVTKObjects()

    # def HandleTracker(self, vtkSelf, role, sensor, matrix):
    #     if role == "Viewer":
    #         print("HandleTracker()")
    #         rvProxy = GetActiveView()
    #         rvProxy.SetPropertyWithName("EyeTransformMatrix", [elt for elt in matrix])
    #         rvProxy.UpdateVTKObjects()

    def HandleTracker(self, vtkSelf, role, sensor, matrix):
        if role == "Viewer":
            print("HandleTracker()")
            rvProxy = GetActiveView()
            rvProxy.SetPropertyWithName("IndependentViews", [*[elt for elt in matrix], *[elt for elt in matrix]])
            rvProxy.UpdateVTKObjects()
