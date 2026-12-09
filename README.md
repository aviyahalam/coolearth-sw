# coolearth-sw

cFS apps and COSMOS targets for CoolEarth, installed into a stock OpenSatKit (OSK) VM.
Assumes OSK is at ~/OpenSatKit-master (the shared OVA).

## First time
1. Make a GitHub account, send the username to Aviya, accept the repo invite.
2. Install git and set your identity:
   sudo apt update && sudo apt install -y git
   git config --global user.name "Your Name"
   git config --global user.email "you@example.com"
3. Create an SSH key and add it on GitHub (Settings > SSH and GPG keys):
   ssh-keygen -t ed25519 -C "you@example.com"
   cat ~/.ssh/id_ed25519.pub
   ssh -T git@github.com    # prints a greeting, then exits with status 1: that is normal
4. Clone and install:
   git clone git@github.com:aviyahalam/coolearth-sw.git ~/coolearth-sw
   cd ~/coolearth-sw && ./install.sh
   Close cFS and COSMOS before running it, and fully restart COSMOS afterwards.
5. Build and start:
   - Stop cFS/Server if running, then check: pgrep -a core-cfsat (empty = stopped; else sudo pkill core-cfsat)
   - Build (wait for status 0), then Start Server/cFS once.
   - Check the startup script: head -12 ~/OpenSatKit-master/cfs/build/exe/cfsat/cf/cfe_es_startup.scr
     The EXAMPLE line must be above the first line starting with "!".
   - Look for "Loading file: /cf/example.so, APP: EXAMPLE" and the init event.
   - In COSMOS: send EXAMPLE NOOP, then SET_MODE. HK_TLM_PKT stays at zero until the app sends HK.

## Updating
git pull && ./install.sh   (safe to re-run)

## Why the startup line position matters
cFE stops reading cfe_es_startup.scr at the first line starting with "!".
install.sh inserts the EXAMPLE line before it and fails loudly if the position is wrong.
