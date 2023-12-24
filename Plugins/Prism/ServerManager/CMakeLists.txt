set(classes
  vtkSMPrismIsSimulationDataDomain
  vtkSMPrismTableArraysDomain
  vtkSMPrismThresholdRangeDomain
  )

vtk_module_add_module(Prism::vtkPrismServerManager
  CLASSES ${classes}
  )

set_property(
  SOURCE
    vtkSMPrismThresholdRangeDomain.cxx
  PROPERTY
    SKIP_UNITY_BUILD_INCLUSION ON)

