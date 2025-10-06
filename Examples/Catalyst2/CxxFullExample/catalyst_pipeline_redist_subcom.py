# script-version: 2.0
from paraview.catalyst import get_args
from paraview.simple import *

from vtkmodules.vtkFiltersParallelDIY2 import vtkRedistributeDataSetToSubCommFilter
from vtkmodules.vtkIOXML import vtkXMLMultiBlockDataWriter
from vtkmodules.vtkParallelCore import vtkMultiProcessController, vtkProcessGroup

###
### Example invocation:
###
###     mpiexec -np 4 CxxFullExampleV2 catalyst_pipeline_redist_subcom.py --writer-process 3
###


def get_writer_process():
    # Check command-line params passed via the CatalystAdaptor
    argv = get_args()
    argc = len(argv)
    for idx in range(argc):
        if argv[idx] == "--writer-process":
            if idx + 1 < argc:
                return int(argv[idx + 1])
    return 0


producer = TrivialProducer(registrationName="grid")

ctlr = vtkMultiProcessController.GetGlobalController()
if not ctlr:
    print("NO MPI CONTROLLER")
    nranks = 1
    rank = 0
else:
    nranks = ctlr.GetNumberOfProcesses()
    rank = ctlr.GetLocalProcessId()

writer_process = get_writer_process()
print(f"rank {rank} of {nranks}: using writer process {writer_process}")

# Create a process group used to identify the writer process(es)
pgroup = vtkProcessGroup()
pgroup.Initialize(ctlr)
pgroup.RemoveAllProcessIds()
pgroup.AddProcessId(writer_process)
subCom = ctlr.CreateSubController(pgroup)

# redistribute to a specific sub group
rdsc = vtkRedistributeDataSetToSubCommFilter()
rdsc.SetController(ctlr)
rdsc.SetSubGroup(pgroup)
# Because the geometry remains contstant over time, we can cache the cuts computed
# the first time
rdsc.SetEnableCutCaching(True)
rdsc.SetInputConnection(producer.SMProxy.GetClientSideObject().GetOutputPort(0))

# write the redistributed data
writer = vtkXMLMultiBlockDataWriter()
writer.SetInputConnection(rdsc.GetOutputPort(0))


def catalyst_execute(info):
    # The targeted writer process writes to:
    #
    #     "output-time-<timestep>/output-time-<timestep>_<rank>.vtu"
    #
    vtuname = f"output-time-{info.timestep}.vtu"
    writer.SetFileName(vtuname)
    writer.Write()
