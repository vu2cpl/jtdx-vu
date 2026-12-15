! JTDX-VU: SuperFox receiver, from WSJT-X (GPLv3) lib/superfox/sfrx_sub.f90.
! Changes: takes JTDX's real*4 audio (dd8) instead of integer*2, no date
! (it was not used), and no $VERIFY$ line (the signature is not checked yet).
subroutine sfrx_sub(nutc,nfqso,ntol,dd0)

  use sfox_mod

  real dd0(NMAX)
  integer*1 xdec(0:49)
  character*13 foxcall
  complex, allocatable :: c0(:)       !Complex form of signal as received
  real, allocatable :: dd(:)
  logical crc_ok

  fsync=nfqso
  ftol=ntol
  fsample=12000.0
  call sfox_init(7,127,50,'no',fspread,delay,fsample,24)
  npts=15*12000

  allocate(c0(NMAX),dd(NMAX))
  dd=dd0
  call sfox_remove_ft8(dd,npts)

  call sfox_ana(dd,npts,c0,npts)

  call sfox_remove_tone(c0,fsync)

  ndepth=3
  dth=0.5
  damp=1.0

  call qpc_decode2(c0,fsync,ftol, xdec,ndepth,dth,damp,crc_ok,   &
       snrsync,fbest,tbest,snr)
  if(crc_ok) then
     nsnr=nint(snr)
     nsignature = 0
     call sfox_unpack(nutc,xdec,nsnr,fbest-750.0,tbest,foxcall,nsignature)
  endif

  deallocate(c0,dd)
  return
end subroutine sfrx_sub
