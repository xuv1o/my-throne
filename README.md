# My Throne

My Throne is an unofficial fork of [Throne](https://github.com/throneproj/Throne), a desktop proxy client built with Qt, sing-box, and Xray. The upstream Throne project does not maintain or endorse this fork.

> **Use at your own risk.** This fork is provided as is, without a warranty or a support commitment. Keep a backup of your configuration before importing it or upgrading. Review changes that affect routing, TUN privileges, or subscription handling before relying on them.

## What this fork changes

- English interface by default, a black and white theme, and monochrome icons from [icons-d2](https://github.com/godwin159/icons-d2).
- Broader subscription import compatibility for SOCKS5h links and Clash entries for SOCKS4, SOCKS4a, and AmneziaWG. Explicit AmneziaWG entries require an `amnezia-wg-option` mapping.
- Subscription logs show download time, HTTP status, and profile change counts. They omit provider error response bodies.
- A Russia Direct profile for split routing.
- A traffic refresh interval of 500–3,000 ms in **Basic Settings → Statistics**. The default is 1,000 ms.

The fork retains upstream support for WireGuard, AmneziaWG, HTTP(S), SOCKS, Shadowsocks, VLESS, VMess, Trojan, Hysteria2, TUIC, and other protocols. See the [upstream documentation](https://throneproj.github.io/) for protocol and routing details.

## Build and run on Linux

[Linux CI](https://github.com/xuv1o/my-throne/actions/workflows/linux-ci.yml) builds the Linux x86-64 GUI and core. Successful build artifacts are attached to the workflow run. The archive includes the Qt runtime and routing rule sets. Extract it and run `My-Throne/Throne`. Upstream releases and upstream package repositories distribute Throne.

For a local source build, install the [upstream Linux build dependencies](https://throneproj.github.io/get_started/installation/#build-from-source), then run these commands from the checkout.

```bash
make gui core
install -m 755 build/native-core/ThroneCore build/ThroneCore
install -m 644 build/native-core/libcronet.so build/libcronet.so
script/run-local.sh
```

## Native Xray controls

Create a **Custom Xray Config** or **Custom Xray Outbound** profile to edit native JSON. Open and save JSON files directly and use **Check with Xray** to validate the draft without starting its listeners. Full configs can define their own policy, DNS, outbounds, routing rules and balancers. Throne still manages its bridge, system proxy, and TUN. Use **Export Config** on a profile to inspect the effective Xray and sing-box configs.

Under **Settings → Preset Settings → Xray**, configure routing domain strategy, access logging, DNS logging, and a native policy object for generated Xray profiles. Full Xray profiles keep their own configuration. The same generated defaults are available through the settings API as `xray_routing_strategy`, `xray_access_log`, `xray_dns_log`, and `xray_policy_json`.

[Desktop and Android builds](https://github.com/xuv1o/my-throne/actions/workflows/build.yml) target Windows x86, x86-64 and ARM64, macOS Intel and Apple Silicon, and Linux x86-64 and ARM64. Android builds produce the core AAR. The Android app itself lives in a separate upstream repository.

## Russia Direct

Choose **Routing → Add Russia Direct preset** to create and activate this profile. VK, Mail.ru, Yandex, Russian banks, and resources restricted to Russian connections use the direct outbound. The Russian blocklist then takes priority over the general Russian-domain rule. Other traffic uses the proxy. The rules match domains and avoid broad Russian IP ranges, which can include unrelated services on shared hosting.

The explicit service domains supplement the maintained [VK](https://github.com/v2fly/domain-list-community/blob/master/data/vk), [Mail.ru Group](https://github.com/v2fly/domain-list-community/blob/master/data/mailru-group), [Yandex](https://github.com/v2fly/domain-list-community/blob/master/data/yandex), and [Russian bank](https://github.com/v2fly/domain-list-community/blob/master/data/category-bank-ru) lists. MetaCubeX publishes the compiled rule sets, and RunetFreedom publishes the [Russian blocklist](https://github.com/runetfreedom/russia-v2ray-rules-dat). The direct outbound uses your ordinary network connection.

## Bring your own settings

Run `python3 script/import-local-settings.py` before the first local launch to copy settings, profiles, routing rules, and custom icons from an existing Linux Throne installation. An optional path argument selects a different source data directory.

The copy lives under the ignored `.local-throne/` directory and can contain credentials. The import refuses to overwrite an existing copy. Keep that directory private.

GitHub Actions runs desktop checks and captures screenshots on a GitHub-hosted VM using synthetic profiles and a temporary data directory.

## License and credits

My Throne is distributed under the [GNU GPL v3](LICENSE). Thanks to the [Throne contributors](https://github.com/throneproj/Throne/graphs/contributors) and the projects it builds on, including [sing-box](https://github.com/SagerNet/sing-box), [Xray-core](https://github.com/XTLS/Xray-core), [Qt](https://www.qt.io/), [Qv2ray](https://github.com/Qv2ray/Qv2ray), [simple-protobuf](https://github.com/tonda-kriz/simple-protobuf), [fkYAML](https://github.com/fktn-k/fkYAML), [quirc](https://github.com/dlbeer/quirc), and [SQLiteCpp](https://github.com/SRombauts/SQLiteCpp).

The monochrome icons are adapted from Vadivam by Praveen Juge, distributed through [icons-d2](https://github.com/godwin159/icons-d2). See the [icon licenses](res/icon/ICONS-D2-LICENSE.md). Service logos come from [Simple Icons](https://github.com/simple-icons/simple-icons), [theSVG](https://github.com/glincker/thesvg), and [selfh.st/icons](https://github.com/selfhst/icons).
