#!/usr/bin/env python3
"""Paramiko-based SSH helper for remote NPU testing.

Usage:
    python3 scripts/remote_ssh.py exec "command"
    python3 scripts/remote_ssh.py docker-exec "command"
    python3 scripts/remote_ssh.py upload local_path remote_path
    python3 scripts/remote_ssh.py download remote_path local_path
    python3 scripts/remote_ssh.py upload-dir local_dir remote_dir

Reads connection config from remote_test_config.yaml (SSH backend).
"""

import argparse
import os
import sys
import stat

import paramiko
import yaml


def load_config(config_path="remote_test_config.yaml"):
    with open(config_path) as f:
        cfg = yaml.safe_load(f)
    ssh_cfg = cfg.get("backends", {}).get("ssh", {})
    if not ssh_cfg.get("enabled"):
        print("SSH backend not enabled", file=sys.stderr)
        sys.exit(1)
    return ssh_cfg


def connect(cfg):
    client = paramiko.SSHClient()
    client.set_missing_host_key_policy(paramiko.AutoAddPolicy())
    kwargs = {
        "hostname": cfg["host"],
        "port": cfg.get("port", 22),
        "username": cfg["user"],
        "timeout": 30,
    }
    if cfg.get("auth_method") == "key":
        kwargs["key_filename"] = cfg.get("identity_file")
    else:
        kwargs["password"] = cfg.get("password")
    client.connect(**kwargs)
    return client


def run_exec(client, cmd, timeout=300):
    stdin, stdout, stderr = client.exec_command(cmd, timeout=timeout)
    rc = stdout.channel.recv_exit_status()
    out = stdout.read().decode("utf-8", errors="replace")
    err = stderr.read().decode("utf-8", errors="replace")
    sys.stdout.write(out)
    if err:
        sys.stderr.write(err)
    return rc


def run_docker_exec(client, cfg, cmd, timeout=300):
    container = cfg.get("docker_container", "")
    if not container:
        print("No docker_container configured, running directly on host", file=sys.stderr)
        return run_exec(client, cmd, timeout)
    escaped = cmd.replace("'", "'\"'\"'")
    full_cmd = f"docker exec {container} bash -c '{escaped}'"
    return run_exec(client, full_cmd, timeout)


def upload_file(client, local_path, remote_path):
    sftp = client.open_sftp()
    remote_dir = os.path.dirname(remote_path)
    if remote_dir:
        _mkdir_p(sftp, remote_dir)
    sftp.put(local_path, remote_path)
    print(f"Uploaded: {local_path} -> {remote_path}")
    sftp.close()


def download_file(client, remote_path, local_path):
    sftp = client.open_sftp()
    os.makedirs(os.path.dirname(local_path) or ".", exist_ok=True)
    sftp.get(remote_path, local_path)
    print(f"Downloaded: {remote_path} -> {local_path}")
    sftp.close()


def upload_dir(client, local_dir, remote_dir):
    sftp = client.open_sftp()
    _mkdir_p(sftp, remote_dir)
    for root, dirs, files in os.walk(local_dir):
        rel = os.path.relpath(root, local_dir)
        remote_root = os.path.join(remote_dir, rel).replace("\\", "/")
        if rel != ".":
            _mkdir_p(sftp, remote_root)
        for f in files:
            local_file = os.path.join(root, f)
            remote_file = os.path.join(remote_root, f).replace("\\", "/")
            sftp.put(local_file, remote_file)
            print(f"  {local_file} -> {remote_file}")
    sftp.close()


def _mkdir_p(sftp, remote_dir):
    dirs_to_create = []
    d = remote_dir
    while d and d != "/":
        try:
            sftp.stat(d)
            break
        except FileNotFoundError:
            dirs_to_create.insert(0, d)
            d = os.path.dirname(d)
    for d in dirs_to_create:
        try:
            sftp.mkdir(d)
        except IOError:
            pass


def main():
    parser = argparse.ArgumentParser(description="Remote SSH helper")
    parser.add_argument("--config", default="remote_test_config.yaml")
    parser.add_argument("--timeout", type=int, default=300)
    sub = parser.add_subparsers(dest="action", required=True)

    p_exec = sub.add_parser("exec")
    p_exec.add_argument("command")

    p_dexec = sub.add_parser("docker-exec")
    p_dexec.add_argument("command")

    p_up = sub.add_parser("upload")
    p_up.add_argument("local_path")
    p_up.add_argument("remote_path")

    p_down = sub.add_parser("download")
    p_down.add_argument("remote_path")
    p_down.add_argument("local_path")

    p_updir = sub.add_parser("upload-dir")
    p_updir.add_argument("local_dir")
    p_updir.add_argument("remote_dir")

    args = parser.parse_args()
    cfg = load_config(args.config)
    client = connect(cfg)

    try:
        if args.action == "exec":
            rc = run_exec(client, args.command, args.timeout)
        elif args.action == "docker-exec":
            rc = run_docker_exec(client, cfg, args.command, args.timeout)
        elif args.action == "upload":
            upload_file(client, args.local_path, args.remote_path)
            rc = 0
        elif args.action == "download":
            download_file(client, args.remote_path, args.local_path)
            rc = 0
        elif args.action == "upload-dir":
            upload_dir(client, args.local_dir, args.remote_dir)
            rc = 0
        else:
            rc = 1
    finally:
        client.close()

    sys.exit(rc)


if __name__ == "__main__":
    main()
