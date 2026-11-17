#!/usr/bin/env python3

import dataclasses
import os
import pathlib
import subprocess

@dataclasses.dataclass
class PortInfo:
	version_string: str
	split_packages: list[str]
	dependencies:   list[str]
	needs_compile:  bool
	failed_compile: bool

def get_port_info(port_dir: pathlib.Path, repo_dir: pathlib.Path) -> PortInfo:
	info = subprocess.check_output('../get-port-info.sh', cwd=port_dir).decode('utf-8').split('\n')

	version_string = info[0]
	split_packages = info[1].split()
	dependencies   = info[2].split()
	needs_compile  = True

	xbps_file = repo_dir / f'{version_string}.xbps'
	if xbps_file.is_file():
		last_compile = xbps_file.stat().st_mtime
		last_update = (port_dir / 'build.sh').stat().st_mtime

		patches_dir = port_dir / 'patches'
		if patches_dir.is_dir():
			last_update = max(last_update, patches_dir.stat().st_mtime, max(patch.stat().st_mtime for patch in patches_dir.rglob("*.patch")))

		needs_compile = last_update > last_compile

	return PortInfo(version_string, split_packages, dependencies, needs_compile, False)

def get_all_ports(port_dir: pathlib.Path, repo_dir: pathlib.Path) -> dict[str, PortInfo]:
	ports = {}
	aliases = {}

	for build_script in port_dir.glob('*/build.sh'):
		directory = build_script.parent
		if directory.is_symlink():
			continue

		port_name = directory.name
		port_info = get_port_info(directory, repo_dir)

		ports[port_name] = port_info

		for split_package in port_info.split_packages:
			aliases[split_package] = port_name

	for port_info in ports.values():
		port_info.dependencies = [aliases.get(dep_name, dep_name) for dep_name in port_info.dependencies]

	return ports

def build_compile_order(ports: dict[str, PortInfo], port_name: str, compile_list: list[PortInfo]) -> bool:
	if port_name in compile_list:
		return False

	port_info = ports[port_name]

	if not port_info.needs_compile:
		if not any(ports[dep_name].needs_compile for dep_name in port_info.dependencies):
			return False
		port_info.needs_compile = True

	for dep_name in port_info.dependencies:
		build_compile_order(ports, dep_name, compile_list)

	compile_list.append(port_name)
	return True

def delete_dir_recursive(path: pathlib.Path):
	if not path.exists():
		return
	for root, dirs, files in path.walk(top_down=False):
		for name in files:
			(root / name).unlink()
		for name in dirs:
			(root / name).rmdir()
	path.rmdir()

os.environ.setdefault('BANAN_ARCH', 'x86_64')

port_dir = pathlib.Path(__file__).resolve().parent
repo_dir = port_dir / 'package' / 'repo'
build_dir = port_dir.parent / 'build'

ports = get_all_ports(port_dir, repo_dir)

compile_list = []
while sum((build_compile_order(ports, port_name, compile_list) for port_name in ports)):
	pass

os.environ['PACKAGE'] = '1'
os.environ['BANAN_XBPS_REPO'] = repo_dir.as_posix()

error_file = open('failed-ports', 'w')
for port_name, port_info in ((port_name, ports[port_name]) for port_name in compile_list):
	if any(ports[dep_name].failed_compile for dep_name in port_info.dependencies):
		error_file.write(f'{port_name} (deps)\n')
		continue

	port_base_dir = port_dir / port_name

	delete_dir_recursive(build_dir)
	delete_dir_recursive(port_base_dir / port_info.version_string)

	if subprocess.run('./build.sh', cwd=port_base_dir).returncode:
		port_info.failed_compile = True
		error_file.write(f'{port_name}\n')
