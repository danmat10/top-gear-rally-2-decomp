def apply(config, args):
    config["baseimg"] = "baserom.us.z64"
    config["myimg"] = "build/tgr2.z64"
    config["mapfile"] = "build/tgr2.map"
    config["source_directories"] = ["src", "include"]
    config["arch"] = "mips"
    config["objdump_executable"] = "mips-linux-gnu-objdump"
    config["make_command"] = ["make"]
