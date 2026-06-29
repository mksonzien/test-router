#!/bin/bash

. autobuild/lede-build-sanity.sh

branch_name=mt7988-mt7990-BE13500
branch_path=autobuild/mt7988-mt7990-BE13500
default_kernel_config=${BUILD_DIR}/target/linux/mediatek/mt7988/config-5.4
default_sdk_config=${branch_path}/.config
kasan=0
external_toolchain=0
# version=
debug=
rel_conf=${BUILD_DIR}/../tools/release_conf/${branch_name}/release.conf
package_conf=${BUILD_DIR}/../tools/release_conf/${branch_name}/package.conf
autobuild_tmp=${BUILD_DIR}/.tmp
mt7988a=1
mt7988a_88d=0
mt7988d=0
mt7988_config=${branch_path}/files/mt7988.config
mt7988a_config=${branch_path}/files/mt7988a.config
mt7988a_88d_config=${branch_path}/files/mt7988a-88d.config
mt7988d_config=${branch_path}/files/mt7988d.config
mt7988_kasan_config=${branch_path}/files/mt7988.kasan.config
mt7988_kasan_kernel_config=${branch_path}/files/mt7988.kasan.kernel.config
mt7988_iap_tops_config=${branch_path}/files/mt7988-iap-tops.config
mt7988_rebb_tops_config=${branch_path}/files/mt7988-rebb-tops.config
tops_type=rebb

one_pcie=0
mt7990_config=${branch_path}/files/mt7990.config
mt7990_map_config=${branch_path}/files/mt7990.map.config
mt7990_cfg80211_config=${branch_path}/files/mt7990.cfg80211.config
cfg80211_on=1
map=1
mt7988d_2adie_triband=0
add_wifi_detect_in_boot=1
ap_driver_version="8.2.1.4"
default_hostapd_version=2.11-devel-2022-07-29
hostapd_version=$default_hostapd_version
default_backport_mac80211_version=5.15.81-1
backport_mac80211_version=$default_backport_mac80211_version


sku=BE13500
mt7988a=0
mt7988d=1
mt7988a_88d=1
# ap_driver_version="8.0.2.0"
be13500_config=${branch_path}/files/be13500.config

extra_args=

parse_arg() {

	local _arg=$1
	local _ifs=$2
	local oIFS="$IFS"

	[ -n "${_ifs}" ] && IFS="${_ifs}" || IFS="="
	set -- ${_arg}
	[ "$1" != "sdk_path" -a "$1" != "branch" -a "$1" != "branch_path" -a "$1" != "cmd" ] && {
		extra_args="$1=$2 ${extra_args}"
	}
	eval "$1=$2"
	IFS="${oIFS}"

}

parse_args() {

	local arg=

	for arg in $@;
	do
		parse_arg ${arg}
	done

}

disable_config() {

	local config_path="$1"; shift
	local options="$1"; shift
	local option=
	local sed_cmd=

	for option in ${options};
	do
		sed_cmd="sed -i '/^${option}=/d' ${config_path}"
		eval $sed_cmd
		sed_cmd="sed -i '/# ${option} /d' ${config_path}"
		eval $sed_cmd
		echo "# ${option} is not set" >> ${config_path}
	done

	return 0

}

enable_config() {

	local config_path="$1"; shift
	local options="$1"; shift
	local value="$1"; shift
	local option=
	local sed_cmd=

	[ -z "$value" ] && value="y"

	for option in ${options};
	do
		sed_cmd="sed -i '/^${option}=/d' ${config_path}"
		eval $sed_cmd
		sed_cmd="sed -i '/# ${option} /d' ${config_path}"
		eval $sed_cmd
		echo "${option}=${value}" >> ${config_path}
	done
	return 0

}

enable_sdk_config() {

	local options="$1"; shift
	local value="$1"; shift

	enable_config ${default_sdk_config} "${options}" "${value}"

}

disable_sdk_config() {

	local options="$1"; shift

	disable_config ${default_sdk_config} "${options}"

}

enable_kernel_config() {

	local options="$1"; shift
	local value="$1"; shift

	enable_config ${default_kernel_config} "${options}" "${value}"

}

disable_kernel_config() {

	local options="$1"; shift

	disable_config ${default_kernel_config} "${options}"

}

do_before_prepare(){

	rm -rf ${branch_path}/.config
	rm -rf ${branch_path}/tools
	rm -rf ${branch_path}/package
	rm -rf ${branch_path}/target

	cp -a ${branch_path}/files/tools ${branch_path}
	cp -a ${branch_path}/files/package ${branch_path}
	cp -a ${branch_path}/files/target ${branch_path}

	cat ${mt7988_config} > ${default_sdk_config}
	[ "$mt7988a" = "1" ] && {
		cat ${mt7988a_config} >> ${default_sdk_config}
	}
	[ "$mt7988d" = "1" ] && {
		cat ${mt7988d_config} >> ${default_sdk_config}
	}
	[ "$mt7988a_88d" = "1" ] && {
		cat ${mt7988a_88d_config} >> ${default_sdk_config}
	}
	case $tops_type in
	rebb) cat ${mt7988_rebb_tops_config} >> ${default_sdk_config} ;;
	iap) cat ${mt7988_iap_tops_config} >> ${default_sdk_config} ;;
	*) ;;
	esac

	#use hostapd master package revision, remove hostapd 2102 patches
	find ${BUILD_DIR}/../mtk-openwrt-feeds/openwrt_patches-21.02 -name "*-2102-hostapd-*.patch" -delete
	find ${BUILD_DIR}/../mtk-openwrt-feeds/openwrt_patches-21.02 -name "*-master-hostapd-*.patch" -delete

	#use mt7986_dev2 branch, remove mt76 master patches
	find ${BUILD_DIR}/../mtk-openwrt-feeds/openwrt_patches-21.02 -name "*-master-mt76-*.patch" -delete

	rm -rf ${BUILD_DIR}/target/linux/mediatek/patches-5.4/0303-mtd-spinand-disable-on-die-ECC.patch


#	rm -rf ${BUILD_DIR}/package/libs/libnl-tiny

#	rm -rf ${BUILD_DIR}/package/network/utils/iw

#	rm -rf ${BUILD_DIR}/package/network/utils/iwinfo

	rm -rf ${BUILD_DIR}/package/network/services/hostapd

	rm -rf ${BUILD_DIR}/package/kernel/mac80211

	[ "$default_hostapd_version" != "$hostapd_version" ] && {
		rm -rf ${branch_path}/package/network/services/hostapd
		cp -a ${branch_path}/files/hostapd-${hostapd_version} ${branch_path}/package/network/services/hostapd
	}

	[ "$default_backport_mac80211_version" != "$backport_mac80211_version" ] && {
		rm -rf ${branch_path}/package/kernel/mac80211
		cp -a ${branch_path}/files/mac80211-${backport_mac80211_version} ${branch_path}/package/kernel/mac80211
	}

	[ "$hostapd_version" = "2.11-devel-2022-07-29" -a "$backport_mac80211_version" = "6.5" ] && {
		cp -a ${branch_path}/files/hostapd-2.11-devel-2022-07-29-for-6.5-patches/* ${branch_path}/package/network/services/hostapd/patches
	}

	[ "$add_wifi_detect_in_boot" = "1" ] && {
		sed -i '/^[\t ]*\[[ ]*![ ]*-f[ ]*\/etc\/config\/wireless[ ]*\]/a \\t\t\/sbin\/wifi detect' ${BUILD_DIR}/package/base-files/files/etc/init.d/boot
	}

	[ -n "${ap_driver_version}" ] && {
		sed -i "s/#define AP_DRIVER_VERSION.*/#define AP_DRIVER_VERSION	\"$ap_driver_version\"/g" ${BUILD_DIR}/../ko_module/wlan_driver/logan/wifi_driver/include/os/rt_linux.h
	}

	[ "$cfg80211_on" = "1" ] && {
		sed -i 's/$(LN) iwconfig $(1)\/usr\/sbin\/iwpriv/$(LN) mwctl $(1)\/usr\/sbin\/iwpriv/g' ${BUILD_DIR}/package/network/utils/wireless-tools/Makefile
	}
	return 0
}

do_after_prepare() {

	patch -f -p1 -d ${BUILD_DIR}/feeds/luci < ${branch_path}/files/patches/0001_disable_web_rollback.patch
	
	return 0
}

do_before_prepare_final() {

	[ "$kasan" = "1" ] && {
		echo "Enable KASAN"
		cat ${mt7988_kasan_config} >> ${default_sdk_config}
		cat ${mt7988_kasan_kernel_config} >> ${default_kernel_config}
	}

#	[ -n "${version}" ] && {
#		echo "version: ${version}"
#		enable_sdk_config CONFIG_BUSYBOX_CUSTOM y
#		enable_sdk_config CONFIG_BUSYBOX_CONFIG_UNAME_OSNAME "\"\GNU/Linux ${version}\""
#	}

	[ "$external_toolchain" = "1" ] && {
		echo "Use external toolchain"
		external_toolchain_path=$(realpath ../external_toolchain)

		enable_sdk_config CONFIG_DEVEL y
		enable_sdk_config CONFIG_EXTRA_OPTIMIZATION "\"-fno-caller-saves -fno-plt -Wno-error=unused-but-set-variable -Wno-error=unused-result\""
		enable_sdk_config CONFIG_EXTERNAL_TOOLCHAIN y
		enable_sdk_config CONFIG_TARGET_NAME "\"aarch64-openwrt-linux-musl\""
		enable_sdk_config CONFIG_TOOLCHAIN_PREFIX "\"aarch64-openwrt-linux-musl-\""
		enable_sdk_config CONFIG_TOOLCHAIN_ROOT "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_EXTERNAL_TOOLCHAIN_LIBC_USE_MUSL y
		enable_sdk_config CONFIG_TOOLCHAIN_LIBC "\"musl\""
		enable_sdk_config CONFIG_TOOLCHAIN_BIN_PATH "\"./usr/bin ./bin\""
		enable_sdk_config CONFIG_TOOLCHAIN_INC_PATH "\"./usr/include ./include/fortify ./include\""
		enable_sdk_config CONFIG_TOOLCHAIN_LIB_PATH "\"./usr/lib ./lib\""
		enable_sdk_config CONFIG_USE_EXTERNAL_LIBC y
		enable_sdk_config CONFIG_LIBC_ROOT_DIR "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_LIBC_FILE_SPEC "\"./aarch64-openwrt-linux-musl/lib/ld-musl-aarch64.so.1 ./aarch64-openwrt-linux-musl/lib/libc.so\""
		enable_sdk_config CONFIG_LIBGCC_ROOT_DIR "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_LIBGCC_FILE_SPEC "\"./aarch64-openwrt-linux-musl/lib/libgcc_s.so ./aarch64-openwrt-linux-musl/lib/libgcc_s.so.1\""
		enable_sdk_config CONFIG_LIBPTHREAD_ROOT_DIR "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_LIBPTHREAD_FILE_SPEC "\"./lib/libpthread{-*.so,.so.*}\""
		enable_sdk_config CONFIG_LIBRT_ROOT_DIR "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_LIBRT_FILE_SPEC "\"./lib/librt{-*.so,.so.*}\""
		enable_sdk_config CONFIG_LIBSTDCPP_ROOT_DIR "\"${external_toolchain_path}\""
		enable_sdk_config CONFIG_LIBSTDCPP_FILE_SPEC "\"./aarch64-openwrt-linux-musl/lib/libstdc++.so ./aarch64-openwrt-linux-musl/lib/libstdc++.so.6 ./aarch64-openwrt-linux-musl/lib/libstdc++.so.6.0.25 ./aarch64-openwrt-linux-musl/lib/libstdc++.so.6.0.25-gdb.py\""
	}

	cat ${mt7990_config} >> ${default_sdk_config}

	[ "$cfg80211_on" = "1" ] && {
		echo "Enable cfg80211"
		cat ${mt7990_cfg80211_config} >> ${default_sdk_config}
	}

	[ "$map" = "1" ] && {
		echo "Enable MAP"
		cat ${mt7990_map_config} >> ${default_sdk_config}
	}

	[ "$mt7988d_2adie_triband" = "1" ] && {
		echo "MT7988D Dual Adie Triband"
		sed -i 's/CONFIG_MTK_WIFI7_3ADIE_TRIBAND=y/CONFIG_MTK_WIFI7_2ADIE_TRIBAND=y/g' ${default_sdk_config}
	}


	cat ${be13500_config} >> ${default_sdk_config}
	return 0
}

do_after_prepare_final() {
	return 0
}

do_before_build() {

	[ ! -d ${autobuild_tmp} ] && mkdir -p ${autobuild_tmp}
	[ ! -f ${autobuild_tmp}/.autobuild_before_prepare_done ] && do_before_prepare && touch ${autobuild_tmp}/.autobuild_before_prepare_done
	[ ! -f ${autobuild_tmp}/.autobuild_prepare_done ] && prepare && touch ${autobuild_tmp}/.autobuild_prepare_done
	[ ! -f ${autobuild_tmp}/.autobuild_after_prepare_done ] && do_after_prepare && touch ${autobuild_tmp}/.autobuild_after_prepare_done
#	[ ! -f ${autobuild_tmp}/.autobuild_prepare_mtwifi_done ] && prepare_mtwifi ${branch_name} && touch ${autobuild_tmp}/.autobuild_prepare_mtwifi_done
	[ ! -f ${autobuild_tmp}/.autobuild_before_prepare_final_done ] && do_before_prepare_final && touch ${autobuild_tmp}/.autobuild_before_prepare_final_done
	[ ! -f ${autobuild_tmp}/.autobuild_prepare_final_done ] && prepare_final ${branch_name} && touch ${autobuild_tmp}/.autobuild_prepare_final_done
	[ ! -f ${autobuild_tmp}/.autobuild_after_prepare_final_done ] && do_after_prepare_final && touch ${autobuild_tmp}/.autobuild_after_prepare_final_done

	return 0
}

do_start_build() {

#	build ${branch_name} -pb || [ "$LOCAL" != "1" ]

	return 0
}

do_build() {

	do_before_build
	do_start_build

	return 0
}

do_release() {

	if [ ! -f ${rel_conf} ] || [ ! -f ${package_conf} ]; then
		echo "no release or pakcage config. release terminated"
	else
		. ${rel_conf}
		. ${package_conf}
		. ${BUILD_DIR}/../tools/release.sh release
	fi

	return 0
}

do_release_build() {

	if [ ! -f ${rel_conf} ] || [ ! -f ${package_conf} ]; then
		echo "no release or pakcage config. release terminated"
	else
		. ${rel_conf}
		. ${package_conf}
		. ${BUILD_DIR}/../tools/release.sh release_build $extra_args
	fi

	return 0
}

parse_args $@

[ "$map" = 1 ] && {
	package_conf=${BUILD_DIR}/../tools/release_conf/${branch_name}/package_map.conf
}


[ -n "${sku}" ] && {
	echo "sku: ${sku}"
#	version="${sku} ${version}"
}


[ "$debug" = "1" ] && {
	set -x
}

[ -n "$cmd" ] || {
	cmd=build
}

case "$cmd" in
	before_build) do_before_build;;
	start_build) do_start_build;;
	build) do_build;;
	release) do_release;;
	release_build) do_release_build;;
	*) help;;
esac

exit 0


[ -n "${sku}" ] && {
	echo "sku: ${sku}"
#	version="${sku} ${version}"
}
