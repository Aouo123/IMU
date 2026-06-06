import asyncio
from bleak import BleakScanner

async def run():
    print("正在掃描藍牙設備...")
    devices = await BleakScanner.discover()
    for d in devices:
        print(f"發現裝置: {d.name} | 位址: {d.address}")

asyncio.run(run())