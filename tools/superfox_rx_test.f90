! JTDX-VU: runs the SuperFox receiver (lib/superfox, sfrx_sub) on a wav file.
! Test signal: WSJT-X's sfoxsim (wsjtx-src/lib/superfox/sfoxsim.f90), e.g.
!   sfoxsim 750 0.3 AW K1JT 3 2 1 0 1 -10      (decodes down to about -17 dB)
! Build, from the build directory:
!   gfortran -O2 -fopenmp ../tools/superfox_rx_test.f90 libwsjt_fort.a libwsjt_cxx.a libwsjt_fort.a \
!     -L$(brew --prefix fftw)/lib -lfftw3f -lfftw3f_threads -lc++ -o sfrx_test
program sfrx_test
  integer*2 iwave(180000)
  real dd(180000)
  character*200 fname
  call getarg(1,fname)
  open(10,file=trim(fname),access='stream',status='old')
  read(10) (iwave(i),i=1,22)        ! 44-byte header
  iwave=0
  read(10,end=1) iwave
1 close(10)
  dd=iwave
  call sfrx_sub(123000,750,100,dd)
  print*,'done'
end program sfrx_test
