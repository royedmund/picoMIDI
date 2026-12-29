"""Stage only. PICOUPD on the Atari makes the installation decision."""
from pathlib import Path
import hashlib,sys
from pc_upload import upload,exchange,check_package,require_pcsync
from wifi_port import WifiPort

def stage(port,package,confirm=input):
    require_pcsync(port)
    installed=exchange(port,"INFO",None)
    print("Pico",installed.decode("ascii"))
    if installed==b'FW 0.9.7':
        print("Check VGA before staging. The startup screen must have shown PICOUPD READY / target A or B.")
        if confirm("Did VGA show READY and the target slot? [y/N] ").strip().lower()!='y':
            raise RuntimeError("No slot confirmation. Nothing uploaded.")
    else:
        status=exchange(port,'UPDSTATUS',None)
        print(status.decode('ascii'))
        if status not in (b'UPDATE A TO B',b'UPDATE B TO A'):
            raise RuntimeError("Check slot status and WIRELESS_UPDATE in WIFI.CFG.")
    data=package.read_bytes()
    ver=check_package(data,tuple(map(int,installed.decode().removeprefix('FW ').split('.'))))
    print("Candidate",'.'.join(map(str,ver)),"SHA256",hashlib.sha256(data).hexdigest())
    print("Replaces any previous SD update package. Does not flash or reboot.")
    if confirm("Stage on this Pico? [y/N] ").strip().lower()!='y':
        print("Cancelled.")
        return
    last=-1
    def progress(done,total):
        nonlocal last
        percent=100*done//total
        if percent//5!=last:
            print(f"{percent}%",flush=True)
            last=percent//5
    upload(port,package,'ATARISIO.UPD','UPDATE',True,progress)
    print("Staged. Press SELECT to leave WIFISYNC, then run D2:>TOOLS>PICOUPD.COM.")
if __name__=='__main__':
    try:
        path=Path(sys.argv[2]) if len(sys.argv)>2 else Path(__file__).resolve().parents[1]/'UPDATE'/'ATARISIO.UPD'
        ip=sys.argv[1] if len(sys.argv)>1 else input("Pico IP from WIFISYNC READY screen: ").strip()
        with WifiPort(ip) as port:
            stage(port,path)
    except (Exception,KeyboardInterrupt) as exc:
        sys.exit(f"Stopped. {exc} Check transfer status before proceeding. Do not install an unverified file.")
