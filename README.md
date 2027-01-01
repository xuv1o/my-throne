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

Tailcat runs in the bundled sing-box core. The **Tor** profile uses the locally installed `tor` executable. **ShadowsocksR** uses `mihomo` and accepts SSR links and Clash entries. **Juicity** uses `juicity-client` and accepts Juicity share links. Install the client you need and make it available on `PATH`. Throne generates its config and starts it for the selected profile. [Tailcat](https://sing-box.sagernet.org/en/docs/configuration/outbound/tailcat/) [Tor](https://sing-box.sagernet.org/en/docs/configuration/outbound/tor/) [ShadowsocksR](https://wiki.metacubex.one/en/config/proxies/ssr/) [Juicity](https://github.com/juicity/juicity/blob/main/cmd/client/README.md)

## Build and run on Linux

Download the Linux x86-64 archive from [Releases](https://github.com/xuv1o/my-throne/releases). It includes the GUI, cores, Qt runtime, and routing rule sets. Extract it and run `My-Throne/Throne`. [Linux CI](https://github.com/xuv1o/my-throne/actions/workflows/linux-ci.yml) also runs a desktop smoke test.

For a local source build, install the [upstream Linux build dependencies](https://throneproj.github.io/get_started/installation/#build-from-source), then run these commands from the checkout.

```bash
make gui core
install -m 755 build/native-core/ThroneCore build/ThroneCore
install -m 644 build/native-core/libcronet.so build/libcronet.so
script/run-local.sh
```

## Native configs and routing

Use **Custom (sing-box outbound)**, **Custom (sing-box endpoint)**, or **Custom (Xray outbound)** to supply native protocol options and still use Throne’s routing. Use **Open JSON**, **Save JSON**, and **Check with Core** from the editor. If a standalone check reports a missing reference to another outbound or rule set, use a full config containing both objects.

Choose **Custom (sing-box config)** or **Custom (Xray config)** for a complete config with its own DNS and routing. A full sing-box config supplies its own listeners. Throne adds the bridge for a full Xray config. Use **Export Config** to inspect what the cores receive.

In **Routing**, create a raw routing profile and use **Open Route JSON** to load rules from a standalone route object or the `route` section of a sing-box config. Choose the destination for any rules that refer to tags from another setup.

Use **Extra Core** for a locally installed client that exposes a SOCKS5 or HTTP CONNECT proxy. Choose its executable and supply its arguments, proxy address, and port. Add `%s` where the client expects a config file path if you enter its config in Throne.

Under **Settings → Preset Settings → Xray**, configure routing domain strategy, access logging, DNS logging, and a native policy object for generated Xray profiles. The same defaults are available through the settings API as `xray_routing_strategy`, `xray_access_log`, `xray_dns_log`, and `xray_policy_json`.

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
