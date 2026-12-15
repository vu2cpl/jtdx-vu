! JTDX-VU: from WSJT-X (GPLv3), lib/superfox/sfox_unpack.f90; FT8 helpers renamed sf_* to keep
! them apart from JTDX's own versions.
subroutine sfox_unpack(nutc,x,nsnr,f0,dt0,foxcall,notp)

  use packjt77
  use packjt, only: unpackgrid
  parameter (NQU1RKS=203514677)
  integer*1 x(0:49)
  integer*8 n58
  logical success
  character*336 msgbits
  character*22 msg(10)            !### only msg(1) is used ??? ###
  character*13 foxcall,c13
  character*10 ssignature
  character*4 crpt(5),grid4
  character*26 freeTextMsg
  character*26 line26
  character*38 c
  logical use_otp
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/'/

  ncq=0
  if (notp.eq.0) then
     use_otp = .FALSE.
  else
     use_otp = .TRUE.
  endif
  write(msgbits,1000) x(0:46)
1000 format(47b7.7)
  read(msgbits(327:329),'(b3)') i3            !Message type
  read(msgbits(1:28),'(b28)') n28           !Standard Fox call
  call unpack28(n28,foxcall,success,1)

  if(i3.eq.1) then
!     Type i3=1 is documented for a compound-Fox c58 layout, but the
!     current transmitter does not emit it and this decoder does not
!     implement the c58 field offsets.  Do not render hound messages with
!     a mis-decoded c28 Fox call.
     go to 900
  else if(i3.eq.2) then                       !Up to 4 Hound calls and free text
     call unpacktext77(msgbits(161:231),freeTextMsg(1:13))
     call unpacktext77(msgbits(232:302),freeTextMsg(14:26))
     do i=26,1,-1
        if(freeTextMsg(i:i).ne.'.') exit
        freeTextMsg(i:i)=' '
     enddo
     line26=freeTextMsg
     call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
  else if(i3.eq.3) then                       !CQ FoxCall Grid     
     read(msgbits(1:58),'(b58)') n58          !FoxCall
     do i=11,1,-1
        j=mod(n58,38)+1
        foxcall(i:i)=c(j:j)
        n58=n58/38
     enddo
     foxcall(12:13)='  '
     read(msgbits(59:73),'(b15)') n15
     call unpackgrid(n15,grid4)
     msg(1)='CQ '//trim(foxcall)//' '//grid4
     line26=trim(msg(1))
     call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
     allz=1
     do i=0,6
        read(msgbits(74+32*i:105+32*i),'(b32)') n32
        if(n32.ne.NQU1RKS) allz=0
     enddo
     if(allz.eq.1) go to 100
     call unpacktext77(msgbits(74:144),freeTextMsg(1:13))
     call unpacktext77(msgbits(145:215),freeTextMsg(14:26))
     do i=26,1,-1
        if(freeTextMsg(i:i).ne.'.') exit
        freeTextMsg(i:i)=' '
     enddo
     if(len(trim(freeTextMsg)).gt.0) then
        line26=freeTextMsg
        call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
     endif
     go to 100
  endif

  j=281
  iz=4                                         !Max number of reports
  if(i3.eq.2) j=141
  do i=1,iz                                    !Extract the reports
     read(msgbits(j:j+4),'(b5)') n
     if(n.eq.31) then
        crpt(i)='RR73'
     else
        write(crpt(i),1006) n-18
1006    format(i3.2)
        if(crpt(i)(1:1).eq.' ') crpt(i)(1:1)='+'
     endif
     j=j+5
  enddo

! Unpack Hound callsigns and format user-level messages:
  iz=9                                          !Max number of hound calls
  if(i3.eq.2 .or. i3.eq.3) iz=4
  do i=1,iz
     j=28*i + 1
     read(msgbits(j:j+27),'(b28)') n28
     call unpack28(n28,c13,success,1)
     if(n28.eq.0 .or. n28.eq.NQU1RKS) cycle 
     msg(i)=trim(c13)//' '//trim(foxcall)
     if(msg(i)(1:3).eq.'CQ ') then
        ncq=ncq+1
     else
        if(i3.eq.2) then
           msg(i)=trim(msg(i))//' '//crpt(i)
        else
           if(i.le.5) msg(i)=trim(msg(i))//' RR73'
           if(i.gt.5) msg(i)=trim(msg(i))//' '//crpt(i-5)
        endif
     endif
     if(ncq.le.1 .or. msg(i)(1:3).ne.'CQ ') then
        line26=trim(msg(i))
        call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
     endif
  enddo

  if(msgbits(306:306).eq.'1' .and. ncq.lt.1) then
     line26='CQ '//foxcall
     call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
  endif

100 read(msgbits(307:326),'(b20)') notp
  if (use_otp) then
      write(ssignature,'(I6.6)') notp
      line26='$VERIFY$ '//trim(foxcall)//' '//trim(ssignature)
      call sfox_line(nutc,nsnr,dt0,nint(f0),line26)
   endif
900 return
end subroutine sfox_unpack

! JTDX-VU: one decode line in JTDX's FT8 format (as ft8_decoded in decoder.f90)
subroutine sfox_line(nutc,nsnr,dt,nfreq,msg26)
  character*26 msg26
  write(*,1000) nutc,nsnr,dt,nfreq,msg26,' '
1000 format(i6.6,i4,f5.1,i5,1x,'~',1x,a26,a1)
  call flush(6)
  return
end subroutine sfox_line
