"""
Test paraview python backward compatibility helper for deprecated proxies.
We use GhostCellsGenerator that is deprecated in 5.12 and renamed as GhostCells.
"""
import paraview

from paraview.simple import *

def main():
    wavelet1 = Wavelet()

    # We test if the ghost cells generator can be instantiated
    generator = GhostCellsGenerator(Input=wavelet1)

    # Verify that the concrete proxy is the deprecated one
    if type(generator).__name__ != "GhostCellsGenerator":
        print("error, proxy is of type ", type(generator).__name__)

    # Now change compatibility to 5.12. This isn't expected to happen this late in a real-world
    # Python script, but it does stress test the backwards compatibility code and verifies that
    # the compatibility version can come after `from paraview.simple import *`
    paraview.compatibility.major = 5
    paraview.compatibility.minor = 12

    generator2 = GhostCellsGenerator(Input=wavelet1)

    # Verify that the concrete proxy is the new one
    if type(generator2).__name__ != "GhostCells":
        print("error, proxy not substituted: is of type ", type(generator2).__name__)

if __name__ == "__main__":
    main()
