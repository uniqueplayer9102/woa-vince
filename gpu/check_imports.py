"""Check direct imports against System32 without extracting Windows files to disk."""
import subprocess
import sys
import pefile

app = pefile.PE('build/VinceGPU.exe')
assert app.FILE_HEADER.Machine == 0xaa64
for library in app.DIRECTORY_ENTRY_IMPORT:
    name = library.dll.decode('ascii')
    data = subprocess.check_output(['wimlib-imagex', 'extract', sys.argv[1], '2',
                                    'Windows/System32/' + name, '--to-stdout'])
    dll = pefile.PE(data=data, fast_load=True)
    dll.parse_data_directories(directories=[0])
    exports = {item.name for item in dll.DIRECTORY_ENTRY_EXPORT.symbols}
    for item in library.imports:
        if item.name not in exports:
            sys.exit(f'Missing {name} export {item.name}')
        print(name, item.name.decode('ascii'))
