build_lib(
  LIBNAME aodv-etx
  SOURCE_FILES
    helper/aodvetx-helper.cc
    model/aodvetx-dpd.cc
    model/aodvetx-id-cache.cc
    model/aodvetx-neighbor.cc
    model/aodvetx-packet.cc
    model/aodvetx-routing-protocol.cc
    model/aodvetx-rqueue.cc
    model/aodvetx-rreq-cache.cc
    model/aodvetx-rtable.cc
    model/aodvetx-neighbor-etx-table.cc
  HEADER_FILES
    helper/aodvetx-helper.h
    model/aodvetx-dpd.h
    model/aodvetx-id-cache.h
    model/aodvetx-neighbor.h
    model/aodvetx-packet.h
    model/aodvetx-routing-protocol.h
    model/aodvetx-rqueue.h
    model/aodvetx-rreq-cache.h
    model/aodvetx-rtable.h
    model/aodvetx-neighbor-etx-table.h
  LIBRARIES_TO_LINK ${libinternet}
                    ${libwifi}
)
