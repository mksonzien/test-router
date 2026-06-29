/* Copyright Statement:
 *
 * (C) 2022  Airoha Technology Corp. All rights reserved.
 *
 * This software/firmware and related documentation ("Airoha Software") are
 * protected under relevant copyright laws. The information contained herein
 * is confidential and proprietary to Airoha Technology Corp. ("Airoha") and/or its licensors.
 * Without the prior written permission of Airoha and/or its licensors,
 * any reproduction, modification, use or disclosure of Airoha Software,
 * and information contained herein, in whole or in part, shall be strictly prohibited.
 * You may only use, reproduce, modify, or distribute (as applicable) Airoha Software
 * if you have agreed to and been bound by the applicable license agreement with
 * Airoha ("License Agreement") and been granted explicit permission to do so within
 * the License Agreement ("Permitted User").  If you are not a Permitted User,
 * please cease any access or use of Airoha Software immediately.
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT AIROHA SOFTWARE RECEIVED FROM AIROHA AND/OR ITS REPRESENTATIVES
 * ARE PROVIDED TO RECEIVER ON AN "AS-IS" BASIS ONLY. AIROHA EXPRESSLY DISCLAIMS ANY AND ALL
 * WARRANTIES, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR NONINFRINGEMENT.
 * NEITHER DOES AIROHA PROVIDE ANY WARRANTY WHATSOEVER WITH RESPECT TO THE
 * SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY, INCORPORATED IN, OR
 * SUPPLIED WITH AIROHA SOFTWARE, AND RECEIVER AGREES TO LOOK ONLY TO SUCH
 * THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO. RECEIVER EXPRESSLY ACKNOWLEDGES
 * THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES
 * CONTAINED IN AIROHA SOFTWARE. AIROHA SHALL ALSO NOT BE RESPONSIBLE FOR ANY AIROHA
 * SOFTWARE RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND AIROHA'S ENTIRE AND
 * CUMULATIVE LIABILITY WITH RESPECT TO AIROHA SOFTWARE RELEASED HEREUNDER WILL BE,
 * AT AIROHA'S OPTION, TO REVISE OR REPLACE AIROHA SOFTWARE AT ISSUE,
 * OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE CHARGE PAID BY RECEIVER TO
 * AIROHA FOR SUCH AIROHA SOFTWARE AT ISSUE.
 */
#include "host_mux_spi_master.h"

int  host_mux_init(platform_bus_cntx_t *bus, platform_bus_config_t *config)
{
    if (bus->fd != -1) {
        LOG_MUX_SPIM_E("host_mux_init, mux exist\n", 0);
        return 0;
    }
    if(bus->type == PLATFORM_BUS_SPI) {
        bus->fd = portable_HAL_SPI_MASTER_INIT(config);
        if (bus->fd == -1) {
            LOG_MUX_SPIM_E("host_mux_init, init fail\n", 0);
            return -1;
        }
    } else {
        return -1;
    }
    return 0;
}

int host_mux_deinit(platform_bus_cntx_t *bus)
{
    if (bus->fd == -1) {
        return 0;
    }
    if (bus->type == PLATFORM_BUS_SPI) {
        if (portable_HAL_SPI_MASTER_DEINIT(bus->fd) == HOST_MUX_STATUS_ERROR) {
            return -1;
        }
        bus->fd = -1;
        return 0;
    }
    
    return -1;
}

host_mux_status_t host_mux_rx(platform_bus_cntx_t bus, uint8_t*buffer, uint32_t *receive_done_data_len)
{
    if (bus.fd == -1) {
        LOG_MUX_SPIM_E("host_mux_rx, mux not open\n", 0);
        return HOST_MUX_STATUS_ERROR;
    }
    if(bus.type == PLATFORM_BUS_SPI) {
        return portable_HAL_SPI_MASTER_RX(bus.fd, buffer, receive_done_data_len);
    } else {
        return HOST_MUX_STATUS_ERROR;
    }
}
host_mux_status_t host_mux_tx(platform_bus_cntx_t bus, uint8_t*buffer,uint32_t *send_done_data_len)
{
    if (bus.fd == -1) {
        LOG_MUX_SPIM_E("host_mux_tx, mux not open\n", 0);
        return HOST_MUX_STATUS_ERROR;
    }
    if(bus.type == PLATFORM_BUS_SPI) {
        return portable_HAL_SPI_MASTER_TX(bus.fd, buffer, send_done_data_len);
    } else {
        return HOST_MUX_STATUS_ERROR;
    }
}


