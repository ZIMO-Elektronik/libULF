#include "../range_matcher.hpp"
#include "f_mdu_ein.hpp"
#include "helper.hpp"

TEST_F(TestMDU_EIN, zpp_lc_dc_query_payload) {
  {
    InSequence i;
    EXPECT_CALL(conn,
                _write(RM(ulf::mdu_ein::bytes2mdu_ein(
                         mdu::make_zpp_lc_dc_query_packet(zpp.developer_code))),
                       _));
    EXPECT_CALL(conn, _read_until(_, _, _, _, _));
  }

  zpp.coded = true;

  bool r{};
  libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_result_success) {
  ON_CALL(conn, _read_until(_, _, _, _, _))
    .WillByDefault(helper::mdu::receive_ack);

  bool r{};
  ASSERT_EQ(libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r),
            LIBULF_OK);
  ASSERT_TRUE(r);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_result_no_success) {
  ON_CALL(conn, _read_until(_, _, _, _, _))
    .WillByDefault(helper::mdu::receive_nak);

  bool r{};
  zpp.coded = true;
  ASSERT_EQ(libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r),
            LIBULF_OK);
  ASSERT_FALSE(r);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_write_error) {
  assertTransmitErrorCalls();

  bool r{};
  zpp.coded = true;
  libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_write_error_result) {
  throwTransmitException();

  bool r{};
  zpp.coded = true;
  ASSERT_NE(libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r),
            LIBULF_OK);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_receive_error) {
  assertReceiveErrorCalls();

  bool r{};
  zpp.coded = true;
  libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r);
}

TEST_F(TestMDU_EIN, zpp_lc_dc_query_receive_error_result) {
  throwReceiveException();

  bool r{};
  zpp.coded = true;
  ASSERT_NE(libulf_mdu_ein_zpp_lc_dc_query(libHandle, zppHandle, &r),
            LIBULF_OK);
}
