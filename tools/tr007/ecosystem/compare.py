"""Contrasta inventarios completos y BMP sin filtros por escena, píxel o intensidad."""
import json
import re

from verify import LAB, PROGRAMS, ROOT, SRC, digest, verify_identity

CASES = {'Extremis': (85, 307), 'Editor': (25, 8), 'Wrath': (111, 12), 'Zero': (33, 6)}
REPOS = ['Vortex-Editor', 'InExtremisPort', 'ZeroToleranceRE', 'WrathOfEarthRE']


def frames(directory, expected):
    listing = [entry.split('  ', maxsplit=1) for entry in (directory/'frames.sha256').read_text().splitlines()]
    result = {name: sha for sha, name in listing}
    assert sorted(result) == sorted(str(p.relative_to(directory)) for p in directory.rglob('*.bmp'))
    assert len(result) == 2*expected
    for name in result:
        if name.startswith('cpu'):
            assert 'gpu'+name[3:] in result
        else:
            assert name.startswith('gpu')
        if directory.name == 'Wrath':
            log = (directory/name[:-4]/'diagnostics.log').read_text()
            assert ('scene=GPU api=metal' if name.startswith('gpu') else 'scene=CPU') in log
    return result


def compare(project):
    ntests, nframes = CASES[project]
    sets = []
    tests = []
    for revision in ('base', 'actual'):
        directory = LAB/revision/project
        verify_identity(ROOT/'build/ecosystem7'/revision, project, directory)
        logs = (directory/'ctest.log').read_text()
        names = sorted(re.findall(r'Test\s+#\d+: (\S+)\s+\.+\s+Passed', logs))
        assert len(names) == ntests, (project, len(names))
        tests.append(names)
        sets.append(frames(directory, nframes))
    assert tests[0] == tests[1] and sets[0].keys() == sets[1].keys()
    different = []
    for name in sets[0]:
        before = LAB/'base'/project/name
        after = LAB/'actual'/project/name
        assert digest(before) == sets[0][name] and digest(after) == sets[1][name]
        if before.read_bytes() != after.read_bytes():
            different.append(name)
    if project == 'Zero':
        assert (LAB/'base/Zero/traces.txt').read_bytes() == (LAB/'actual/Zero/traces.txt').read_bytes()
    return {'tests': ntests, 'frames_per_backend': nframes, 'different': different}


def main():
    report = {}
    for revision in ('base', 'actual'):
        report[revision] = (LAB/revision/'identity.txt').read_text().strip()
    assert report['base'] != report['actual']
    for repo in REPOS:
        # Las pruebas usan copias locales. Se verifican los ficheros de producción
        # y pruebas contra el árbol de trabajo, incluidas las ediciones sin commit.
        for folder in ('src', 'tests', 'levelkit', 'include', 'cmake', 'tools'):
            for path in (SRC/repo/folder).rglob('*'):
                if path.is_file() and path.suffix in ('.h', '.cpp', '.cmake', '.txt', '.py'):
                    assert digest(path) == digest(ROOT.parent/path.relative_to(SRC)), path
        assert digest(SRC/repo/'CMakeLists.txt') == digest(ROOT.parent/repo/'CMakeLists.txt')
    for project in PROGRAMS:
        report[project] = compare(project)
        print(project, report[project])
    (LAB/'results.json').write_text(json.dumps(report, indent=2)+'\n')
    assert all(not report[project]['different'] for project in PROGRAMS)


if __name__ == '__main__':
    main()
